#pragma once
#include "clipboard.hpp"
namespace cy {
inline bool telegram(HWND h) {
    if(!h || !IsWindowVisible(h) || (GetWindowLongPtrW(h,GWL_EXSTYLE)&WS_EX_TOOLWINDOW))return false;
    wchar_t kind[96]={};
    if(!GetClassNameW(h,kind,96)||!wcscmp(kind,L"#32770")||!wcscmp(kind,L"#32768"))return false;
    auto pid=process(h);if(!pid)return false;
    auto handle=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid);
    if(!handle)return false;
    wchar_t path[4096]={}; DWORD n=4096;
    auto ok=QueryFullProcessImageNameW(handle,0,path,&n);
    CloseHandle(handle);
    auto leaf=wcsrchr(path,L'\\');
    return ok&&leaf&&!_wcsicmp(leaf+1,L"Telegram.exe");
}
struct Windows {
    int count=0;
    HWND chosen=nullptr;
    static BOOL CALLBACK check(HWND h,LPARAM param){
        if(GetWindow(h,GW_OWNER) || !telegram(h))return TRUE;
        RECT rc{};
        if(!IsIconic(h) && (!GetClientRect(h,&rc)||rc.right<310||rc.bottom<290))return TRUE;
        auto &all=*(Windows*)param;
        all.count++;all.chosen=h;
        return all.count<2;
    }
    Windows(){EnumWindows(check,(LPARAM)this);}
};
inline HWND focusOf(HWND h){
    GUITHREADINFO gi{sizeof(gi)};
    auto id=GetWindowThreadProcessId(h,nullptr);
    if(!id||!GetGUIThreadInfo(id,&gi)||(gi.flags&(GUI_INMENUMODE|GUI_INMOVESIZE|GUI_POPUPMENUMODE)))return nullptr;
    return gi.hwndFocus;
}
inline wstring titleOf(HWND h){
    wchar_t title[1024]={}; GetWindowTextW(h,title,1024);
    wstring s=title;
    // Ignore the unread count in the application's window title.
    size_t start=s.rfind(L" (");
    if(start!=wstring::npos&&s.back()==L')'&&s.find_first_not_of(L"0123456789+ ",start+2)==s.size()-1)s.resize(start);
    return s;
}
inline bool held(int vk){return (GetAsyncKeyState(vk)&0x8000)!=0;}
inline bool userAction(){
    for(auto key:{VK_LBUTTON,VK_RBUTTON,VK_MBUTTON,VK_SHIFT,VK_CONTROL,VK_MENU,
                  VK_LWIN,VK_RWIN,VK_ESCAPE,VK_TAB,VK_RETURN,VK_UP,VK_DOWN})if(held(key))return true;
    return false;
}
inline bool keyGroup(std::initializer_list<int> codes){
    INPUT input[12]={};
    const UINT size=(UINT)codes.size();
    if(size==0||size>6)return false;
    UINT i=0;
    for(auto k:codes){
        INPUT entry={};entry.type=INPUT_KEYBOARD;entry.ki.wVk=(WORD)k;
        entry.ki.wScan=(WORD)MapVirtualKeyW(k,MAPVK_VK_TO_VSC);
        if(k==VK_HOME||k==VK_END)entry.ki.dwFlags|=KEYEVENTF_EXTENDEDKEY;
        input[i]=entry;entry.ki.dwFlags|=KEYEVENTF_KEYUP;
        input[2*size-i-1]=entry;i++;
    }
    UINT n=SendInput(2*size,input,sizeof(INPUT));
    if(n && n<2*size){
        auto j=std::max(n,size);
        SendInput(2*size-j,input+j,sizeof(INPUT));
    }
    return n==size*2;
}
void refreshView(bool follow=false);
void notice(const wstring &msg,bool error=false);
struct Engine {
    enum Phase {Idle,Activate,Prepare,InspectDraft,WriteDraft,ReadDraft,Attach,
        AwaitCaption,CheckTransition,CheckWhole,WaitForPrefill,CheckAgain,
        WriteMissing,Verify,Settle,FinalRead,AwaitReturn,InspectReturn,Pause};
    enum class Read {Empty,Match,Different,Busy,External};
    Phase phase=Idle;
    HWND owner=nullptr,target=nullptr;
    DWORD pid=0, verifiedSequence=0;
    wstring chat;
    Text status={L"برای شروع، چت مقصد را باز کنید.",L"Open the destination chat to get started."};
    bool failed=false,choosing=false,issued=false;
    vector<Video> list;
    size_t index=0;
    ULONGLONG since=0,renderedAt=0,sentAt=0;
    bool moved=false, repaired=false, recoveryStable=false, ctrlEnter=false;
    HGLOBAL pending=nullptr;
    UINT renderFmt=0;
    PreviousClip original;
    bool busy()const{return phase!=Idle;}
    const wstring& name()const{return list[index].caption;}
    void resetData(){
        if(pending)GlobalFree(pending);
        pending=nullptr;renderedAt=0;renderFmt=0;
    }
    void render(UINT fmt){
        if(pending&&fmt==renderFmt&&SetClipboardData(fmt,pending)){
            pending=nullptr;renderedAt=GetTickCount64();
        }
    }
    void set(Phase next,Text msg={}){
        phase=next;since=GetTickCount64();
        if(msg.get()){status=msg;refreshView(next==Prepare);}
    }
    bool same()const{
        if(!target || GetForegroundWindow()!=target || process(target)!=pid ||
           IsIconic(target)||!IsWindowEnabled(target)||titleOf(target)!=chat)return false;
        auto f=focusOf(target);
        return f&&(f==target||IsChild(target,f));
    }
    void closeRun(){
        KillTimer(owner,2);
        original.restore(owner,pid,verifiedSequence);
        resetData();phase=Idle;target=nullptr;pid=verifiedSequence=0;
    }
    wstring statusText()const{
        if(status.get())return status.get();
        if(!persian&&list.size()==1)return L"1 video queued in Telegram.";
        return number(list.size())+tr(L" ویدئو به صف ارسال تلگرام سپرده شد.",L" videos queued in Telegram.");
    }
    void finish(Text reason={}){
        closeRun();failed=reason.get()!=nullptr;
        status=reason;
        if(failed&&issued)status={L"وضعیت ارسال آخرین ویدئو را در تلگرام بررسی کنید. (۵۱)",L"Check the last video in Telegram before retrying. (51)"};
        refreshView(true);notice(statusText(),failed);
    }
    void cancel(){
        if(busy())finish({L"صف متوقف شد. موارد قبلی را در تلگرام بررسی کنید.",L"Queue stopped. Check earlier videos in Telegram."});
    }
    void clearQueue(){
        // Only stop the local automation. Telegram owns any uploads already submitted.
        if(busy())closeRun();
        list.clear();
        index=0;
        failed=issued=moved=repaired=recoveryStable=false;
        since=sentAt=0;
        chat.clear();
        status={L"صف خالی شد. می‌توانید ویدئوهای جدید را اضافه کنید.",L"Queue cleared. You can add more videos."};
        refreshView(true);
    }
    void start(vector<Video> items){
        if(busy()||choosing||items.empty())return;
        list.swap(items);index=0;failed=issued=moved=false;verifiedSequence=0;
        refreshView(true);
        Windows all;
        if(!all.count){finish({L"چت مقصد را در تلگرام دسکتاپ باز کنید. (۱۱)",L"Open the destination chat in Telegram Desktop. (11)"});return;}
        if(all.count>1){finish({L"فقط یک پنجرهٔ تلگرام باز بگذارید. (۱۲)",L"Keep only one Telegram window open. (12)"});return;}
        target=all.chosen;pid=process(target);
        if(!IsWindowEnabled(target)){finish({L"پنجرهٔ فرعی تلگرام را ببندید. (۱۳)",L"Close the dialog in Telegram. (13)"});return;}
        if(!readable(list[0])){finish({L"فایل خالی است یا در دسترس نیست. (۱۴)",L"The file is empty or unavailable. (14)"});return;}
        set(Activate,{L"در حال فعال کردن تلگرام…",L"Switching to Telegram…"});
        if(IsIconic(target))ShowWindowAsync(target,SW_RESTORE);
        SetForegroundWindow(target);SetTimer(owner,2,32,nullptr);
    }
    bool keys(std::initializer_list<int> group)const{
        return same()&&!userAction()&&keyGroup(group);
    }
    // A clipboard change from another program invalidates this transaction.
    bool ours()const{
        HWND source=GetClipboardOwner();
        return source==owner || (process(source)==pid && verifiedSequence &&
                GetClipboardSequenceNumber()==verifiedSequence);
    }
    bool publish(UINT format,bool first=false){
        ClipGuard lock(owner);
        if(!lock.open || (!first&&!ours()) || !EmptyClipboard())return false;
        resetData();
        bool good=false;
        if(format==CF_HDROP){
            // Do not advance to the text check until the attachment has been requested.
            pending=fileBlock(list,(int)index);
            if(!pending)return false;
            renderFmt=CF_HDROP;
            SetClipboardData(CF_HDROP,nullptr);
            good=!!IsClipboardFormatAvailable(CF_HDROP);
        }else if(format==CF_UNICODETEXT){
            good=put(format,block(name().c_str(),(name().size()+1)*sizeof(wchar_t)));
        }else{
            // A private, text-free clipboard marker distinguishes an empty edit from
            // the caption we just pasted, even for consecutive identical filenames.
            DWORD mark=1;
            good=put(RegisterClipboardFormatW(L"TelegramAutoCaption.Readback.1"),block(&mark,sizeof mark));
        }
        noHistory();return good;
    }
    bool probe(bool toStart=false,bool first=false){
        if(!publish(0,first))return false;
        bool selected=toStart?keys({VK_LCONTROL,VK_LSHIFT,VK_HOME}):keys({VK_LCONTROL,'A'});
        return selected&&keys({VK_LCONTROL,'C'});
    }
    Read inspect(){
        HWND source=GetClipboardOwner();
        if(source==owner)return Read::Empty;
        if(!source)return Read::Busy;
        if(process(source)!=pid)return Read::External;
        ClipGuard lock(owner);
        if(!lock.open||GetClipboardOwner()!=source)return Read::Busy;
        auto mem=GetClipboardData(CF_UNICODETEXT);
        if(!mem)return Read::Busy;
        auto bytes=GlobalSize(mem);
        if(bytes<sizeof(wchar_t))return Read::Busy;
        auto ptr=(const wchar_t*)GlobalLock(mem);
        if(!ptr)return Read::Busy;
        auto len=(name().size()+1)*sizeof(wchar_t);
        bool equal=bytes>=len&&!memcmp(ptr,name().c_str(),len);
        Read result=equal?Read::Match:(*ptr==0?Read::Empty:Read::Different);
        GlobalUnlock(mem);verifiedSequence=GetClipboardSequenceNumber();
        return result;
    }
    void clipError(){finish({L"کلیپ‌بورد در دسترس نیست یا تغییر کرد. (۲۱)",L"Clipboard unavailable or changed. (21)"});}
    bool readResult(Read &r,ULONGLONG elapsed,int settle=300){
        if(elapsed<(phase==FinalRead?35u:120u))return false;
        r=inspect();
        if(r==Read::External){clipError();return false;}
        if(r==Read::Busy){
            if(elapsed>2300)clipError();
            return false;
        }
        return r!=Read::Empty||elapsed>=(ULONGLONG)settle;
    }
    void settle(){
        // Never submit while the whole caption remains selected. Give Telegram
        // time to apply asynchronous changes, such as a late preview refresh.
        if(!keys({VK_LCONTROL,VK_END})){finish({L"کادر کپشن فعال نیست. (۳۶)",L"The caption field lost focus. (36)"});return;}
        set(Settle,{L"در حال بررسی نهایی کپشن…",L"Checking the caption before sending…"});
    }
    void next(){
        issued=false;++index;
        if(index==list.size()){finish();return;}
        set(Pause,{L"در حال آماده‌سازی فایل بعدی…",L"Preparing the next file…"});refreshView(true);
    }
    void tick(){
        if(!busy())return;
        auto now=GetTickCount64(),elapsed=now-since;
        if(held(VK_ESCAPE)){cancel();return;}
        if(phase==Activate){
            if(elapsed>4500){finish({L"تلگرام فعال نشد. چت مقصد را باز بگذارید. (۱۵)",L"Could not activate Telegram. Leave the chat open. (15)"});return;}
            if(GetForegroundWindow()!=target||IsIconic(target)){
                if(elapsed<650&&!IsIconic(target))SetForegroundWindow(target);
                return;
            }
            if(elapsed<600||userAction())return;
            chat=titleOf(target);
            if(!telegram(target)||!same())return;
            if(!original.save(owner)){clipError();return;}
            if(!probe(false,true)){clipError();return;}
            set(InspectDraft,{L"در حال بررسی کادر پیام…",L"Checking the message field…"});return;
        }
        if(!same()){finish({L"پنجره یا مقصد تغییر کرد. صف متوقف شد. (۱۶)",L"The window or chat changed. Queue stopped. (16)"});return;}
        if(userAction()&&elapsed>130){cancel();return;}
        if(elapsed>26000){finish({L"تلگرام پاسخ نداد. صف متوقف شد. (۱۷)",L"Telegram did not respond. Queue stopped. (17)"});return;}
        Read r=Read::Busy;
        switch(phase){
        case Prepare:
            if(!readable(list[index])){finish({L"فایل در دسترس نیست. (۱۴)",L"File unavailable. (14)"});return;}
            if(!probe()){clipError();return;}
            set(InspectDraft,{L"در حال بررسی کادر پیام…",L"Checking the message field…"});break;
        case InspectDraft:
            if(!readResult(r,elapsed,340))return;
            if(r!=Read::Empty){
                finish({L"کادر پیام خالی نیست. پیش‌نویس را بررسی کنید. (۲۲)",L"The message field contains a draft. Check it first. (22)"});return;
            }
            moved=repaired=recoveryStable=false;
            // Telegram Desktop copies the current draft into its file preview.
            // Write it first and confirm a fresh copy from the composer.
            if(!publish(CF_UNICODETEXT)||!keys({VK_LCONTROL,'V'})){clipError();return;}
            set(WriteDraft,{L"در حال درج نام پیش از پیوست ویدئو…",L"Entering the filename before attaching the video…"});break;
        case WriteDraft:
            if(elapsed<400)return;
            if(!probe()){clipError();return;}
            set(ReadDraft);break;
        case ReadDraft:
            if(!readResult(r,elapsed,850))return;
            if(r!=Read::Match){finish({L"نام فایل در کادر پیام تأیید نشد. (۲۳)",L"Could not verify the filename in the message field. (23)"});return;}
            // Establish a known cursor position. The new caption editor starts at
            // the END of the copied draft, while an ignored paste stays at START.
            if(!keys({VK_LCONTROL,VK_HOME})){finish({L"کادر پیام فعال نیست. (۲۴)",L"The message field lost focus. (24)"});return;}
            set(Attach,{L"در حال پیوست ویدئو…",L"Attaching the video…"});break;
        case Attach:
            if(elapsed<140)return;
            if(!publish(CF_HDROP)||!keys({VK_LCONTROL,'V'})){clipError();return;}
            set(AwaitCaption,{L"در انتظار باز شدن کپشن…",L"Waiting for the caption field…"});break;
        case AwaitCaption:
            if(elapsed>19000){finish({L"تلگرام پیوست را دریافت نکرد. (۳۱)",L"Telegram did not receive the attachment. (31)"});return;}
            if(GetClipboardOwner()!=owner){clipError();return;}
            if(!renderedAt||now<renderedAt+880)return;
            if(!probe(true)){clipError();return;}
            set(CheckTransition,{L"در حال بررسی کادر کپشن…",L"Checking the caption field…"});break;
        case CheckTransition:
            if(!readResult(r,elapsed,490))return;
            moved=r==Read::Match;
            if(!probe()){clipError();return;}
            set(CheckWhole);break;
        case CheckWhole:
            if(!readResult(r,elapsed,500))return;
            if(r==Read::Different){finish({L"کپشن با نام ویدئو یکسان نیست. (۳۲)",L"The caption does not match the filename. (32)"});return;}
            if(r==Read::Match){
                if(!moved){finish({L"انتقال نام به پیش‌نمایش تأیید نشد. (۳۳)",L"Could not verify the filename in the preview. (33)"});return;}
                settle();return;
            }
            // Some versions leave the new field blank. Give a slow preview time
            // to settle. Never append the name to an existing caption.
            set(WaitForPrefill,{L"در انتظار آماده شدن کادر کپشن…",L"Waiting for Telegram to load the caption…"});break;
        case WaitForPrefill:
            if(elapsed<880)return;
            if(!probe()){clipError();return;}
            set(CheckAgain);break;
        case CheckAgain:
            if(!readResult(r,elapsed,420))return;
            if(r==Read::Different){finish({L"متن دیگری در کادر کپشن است. (۳۲)",L"The caption contains different text. (32)"});return;}
            if(r==Read::Match){settle();return;}
            if(!publish(CF_UNICODETEXT)||!keys({VK_LCONTROL,'V'})){clipError();return;}
            repaired=true;
            set(WriteMissing,{L"در حال تکمیل کپشن خالی…",L"Filling in the missing caption…"});break;
        case WriteMissing:
            if(elapsed<500)return;
            if(!probe()){clipError();return;}
            set(Verify);break;
        case Verify:
            if(!readResult(r,elapsed,950))return;
            if(r!=Read::Match){finish({L"کپشن تأیید نشد. ارسال انجام نشد. (۳۴)",L"Could not verify the caption. Video not sent. (34)"});return;}
            settle();break;
        case Settle:
            if(elapsed<590)return;
            // Do a fresh read of the actual edit, even if the OLD clipboard
            // still contains the expected string. Leave the caret at the end.
            if(!probe()||!keys({VK_LCONTROL,VK_END})){clipError();return;}
            set(FinalRead);break;
        case FinalRead:
            if(!readResult(r,elapsed,550))return;
            if(r==Read::Empty&&!repaired){
                set(WaitForPrefill,{L"کپشن پاک شد. در حال بررسی مجدد…",L"Caption cleared. Checking again…"});return;
            }
            if(r!=Read::Match||!same()||!telegram(target)||userAction()){
                finish({L"کپشن خالی یا تغییرکرده بود. ارسال متوقف شد. (۳۵)",L"Caption empty or changed. Sending stopped. (35)"});return;
            }
            if(repaired&&!recoveryStable){
                // If this client cleared the caption once, ensure the replacement
                // has survived another edit cycle before permitting submission.
                recoveryStable=true;
                set(Settle,{L"در حال بررسی مجدد کپشن بازیابی‌شده…",L"Checking the restored caption again…"});return;
            }
            // Normal Enter avoids the Ctrl+Shift+Enter combination and its
            // client-specific behavior. Support the alternative Telegram preference.
            if(!(ctrlEnter?keys({VK_LCONTROL,VK_RETURN}):keys({VK_RETURN}))){
                finish({L"فرمان ارسال اجرا نشد. (۴۱)",L"The send shortcut failed. (41)"});return;
            }
            issued=true;sentAt=now;
            set(AwaitReturn,{L"در انتظار بازگشت تلگرام به چت…",L"Waiting for Telegram to return to the chat…"});break;
        case AwaitReturn:
            if(now-sentAt>22000){finish({L"ارسال تأیید نشد.",L"Could not confirm the send action."});return;}
            if(elapsed<900)return;
            if(!probe()){clipError();return;}
            set(InspectReturn);break;
        case InspectReturn:
            if(!readResult(r,elapsed,410))return;
            if(r==Read::Match){set(AwaitReturn);return;}
            if(r!=Read::Empty){finish({L"متن کادر پیام تغییر کرد.",L"The message field changed."});return;}
            next();break;
        case Pause:
            if(elapsed>=410)set(Prepare,{L"آماده‌سازی ویدئوی بعدی…",L"Preparing the next video…"});
            break;
        default:break;
        }
    }
};
}
