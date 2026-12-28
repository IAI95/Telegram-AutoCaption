#include "engine.hpp"
#include "drop.hpp"
#include <commctrl.h>
#include <commdlg.h>
#include <windowsx.h>
#include <cmath>

namespace cy {
constexpr wchar_t Class[]=L"TelegramAutoCaptionMain1", ToastClass[]=L"TelegramAutoCaptionStatus1", AppName[]=L"Telegram AutoCaption 1.0.1";
constexpr COLORREF teal=RGB(8,125,121), dark=RGB(20,46,57), dim=RGB(78,100,111),
    bg=RGB(244,248,249), white=RGB(255,255,255), line=RGB(219,230,232),
    tint=RGB(225,246,241), pale=RGB(239,245,247), deep=RGB(5,94,92);
constexpr int W=600,H=604;
enum { Add=10, Help, Stop, Entries, KeyMode, ClearQueue, Farsi, English };
Engine e;
HINSTANCE instance;
HWND root,toast,rows;
double scale;
HFONT body,bold,small,medium,header;
HBRUSH surface;
HICON mark, flags[4]{};
wstring toastMsg;
bool warning=false,showHelp=false,keyboardFocus=false;

int px(int n){return (int)std::lround(scale*n);}
RECT rect(int x,int y,int w,int h){return {px(x),px(y),px(x+w),px(y+h)};}
HFONT type(int h,int weight=400) {
    return CreateFontW(-px(h),0,0,0,weight,0,0,0,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,
        CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH|FF_DONTCARE,L"Segoe UI");
}
void fill(HDC dc,RECT r,COLORREF c){
    HBRUSH b=CreateSolidBrush(c);FillRect(dc,&r,b);DeleteObject(b);
}
void card(HDC dc, RECT r, COLORREF c, COLORREF edge, int radius=12){
    auto pen=CreatePen(PS_SOLID,1,edge);auto b=CreateSolidBrush(c);
    auto old=SelectObject(dc,b);auto op=SelectObject(dc,pen);
    RoundRect(dc,r.left,r.top,r.right,r.bottom,px(radius*2),px(radius*2));
    SelectObject(dc,old);SelectObject(dc,op);DeleteObject(b);DeleteObject(pen);
}
void label(HDC dc,const wstring& text,RECT r,HFONT font,COLORREF c, UINT align=DT_RIGHT|DT_RTLREADING){
    auto old=SelectObject(dc,font);
    SetBkMode(dc,TRANSPARENT);
    SetTextColor(dc,c);
    DrawTextW(dc,text.c_str(),(int)text.size(),&r,DT_SINGLELINE|DT_VCENTER|DT_NOPREFIX|DT_END_ELLIPSIS|align);
    SelectObject(dc,old);
}
void notice(const wstring &msg,bool error){
    toastMsg=msg;warning=error;
    MONITORINFO mi{sizeof(mi)};
    auto monitor=MonitorFromWindow(GetForegroundWindow(),MONITOR_DEFAULTTONEAREST);
    GetMonitorInfoW(monitor,&mi);
    const auto area=mi.rcWork;
    int w=std::min(px(570),(int)(area.right-area.left)-px(24));
    SetWindowPos(toast,HWND_TOPMOST,(area.left+area.right-w)/2,area.top+px(20),w,px(52),
        SWP_SHOWWINDOW|SWP_NOACTIVATE|SWP_NOOWNERZORDER);
    InvalidateRect(toast,nullptr,FALSE);SetTimer(toast,7,error?4900:2750,nullptr);
}
LRESULT CALLBACK toastProc(HWND h,UINT m,WPARAM wp,LPARAM lp) {
    if(m==WM_PAINT){
        PAINTSTRUCT p;HDC dc=BeginPaint(h,&p);
        RECT r;GetClientRect(h,&r);
        fill(dc,r,warning?RGB(139,58,43):dark);
        RECT b=r;b.left=r.right-px(6);
        fill(dc,b,warning?RGB(255,181,137):RGB(89,220,192));
        InflateRect(&r,-px(12),0);
        label(dc,toastMsg,r,medium,white,DT_CENTER|(persian?DT_RTLREADING:0));
        EndPaint(h,&p);return 0;
    }
    if(m==WM_TIMER){KillTimer(h,7);ShowWindow(h,SW_HIDE);return 0;}
    if(m==WM_NCHITTEST)return HTTRANSPARENT;
    if(m==WM_MOUSEACTIVATE)return MA_NOACTIVATE;
    return DefWindowProcW(h,m,wp,lp);
}
void refreshView(bool follow){
    if(!rows)return;
    auto count=(int)e.list.size();
    if(follow||SendMessageW(rows,LB_GETCOUNT,0,0)!=count){
        SendMessageW(rows,WM_SETREDRAW,FALSE,0);
        if(!count)SendMessageW(rows,LB_RESETCONTENT,0,0);
        else if(SendMessageW(rows,LB_GETCOUNT,0,0)!=count)SendMessageW(rows,LB_SETCOUNT,count,0);
        if(count){
            const auto idx=std::min((int)e.index,count-1);
            SendMessageW(rows,LB_SETCURSEL,idx,0);SendMessageW(rows,LB_SETTOPINDEX,std::max(0,idx-1),0);
        }
        SendMessageW(rows,WM_SETREDRAW,TRUE,0);
    }
    ShowWindow(rows,count&&!showHelp?SW_SHOWNA:SW_HIDE);
    EnableWindow(GetDlgItem(root,Add),!e.busy());
    EnableWindow(GetDlgItem(root,Stop),e.busy());
    EnableWindow(GetDlgItem(root,ClearQueue),count>0);
    EnableWindow(GetDlgItem(root,KeyMode),!e.busy());
    for(int id:{Farsi,English,Help})EnableWindow(GetDlgItem(root,id),!e.busy());
    InvalidateRect(root,nullptr,FALSE);
    InvalidateRect(rows,nullptr,FALSE);
}
constexpr UINT rtl=DT_RIGHT|DT_RTLREADING;
UINT center(){return DT_CENTER|(persian?DT_RTLREADING:0);}
UINT direction(){return persian?rtl:DT_LEFT;}
// Positions within the content cards are described left-to-right. Keep the
// header stable when the language changes, mirror the content below it.
RECT place(int x,int y,int w,int h){return rect(persian?W-x-w:x,y,w,h);}
void instructions(HDC dc){
    card(dc,rect(22,91,556,490),white,line);
    auto entry=[&](int i,Text title,Text first,Text second){
        int y=105+(i-1)*94;
        if(i>1)fill(dc,rect(42,y-10,516,1),line);
        card(dc,place(39,y+1,26,26),tint,tint,13);
        label(dc,number(i),place(39,y,26,26),medium,deep,DT_CENTER);
        label(dc,title.get(),place(76,y,484,28),bold,dark,direction());
        label(dc,first.get(),place(40,y+29,520,22),body,dim,direction());
        label(dc,second.get(),place(40,y+52,520,22),body,dim,direction());
    };
    entry(1,{L"انتخاب مقصد",L"Choose the destination"},
        {L"فقط چت مقصد را در تلگرام باز بگذارید. کادر پیام باید خالی باشد.",L"Open only the destination chat. Leave the message field empty."},
        {L"برای آزمایش اول از «پیام‌های ذخیره‌شده» استفاده کنید.",L"Use Saved Messages for your first test."});
    entry(2,{L"تنظیمات تلگرام",L"Check Telegram settings"},
        {L"حالت ارسال فشرده را در تلگرام فعال کنید.",L"Select compressed video mode in Telegram."},
        {L"اگر با Ctrl+Enter ارسال می‌کنید، گزینهٔ مربوط را در برنامه فعال کنید.",L"If you send with Ctrl+Enter, tick the box in this app."});
    entry(3,{L"ارسال بدون تأیید",L"Send without confirmation"},
        {L"یک یا چند ویدئو را روی پنجره رها کنید. هر ویدئو جداگانه ارسال می‌شود.",L"Drop one or more videos here. Each sends as a separate post."},
        {L"کپشن نام فایل بدون پسوند است. تا پایان صف، پنجره را تغییر ندهید.",L"Each caption uses the filename without its extension."});
    entry(4,{L"توقف و خالی کردن صف",L"Stop or clear the queue"},
        {L"با Esc ارسال را متوقف کنید. «خالی کردن صف» فهرست را هم پاک می‌کند.",L"Esc stops sending. Clear queue also clears the list."},
        {L"فایل‌ها و موارد تحویل‌شده به تلگرام تغییری نمی‌کنند.",L"Your files and uploads already in Telegram are unaffected."});
    entry(5,{L"زبان برنامه",L"Language"},
        {L"هر بار برنامه با زبان نمایش ویندوز باز می‌شود. زبان جایگزین انگلیسی است.",L"The app starts in Persian on Persian Windows, English otherwise."},
        {L"با پرچم‌های بالا زبان را تا زمان بستن برنامه تغییر دهید.",L"Select a flag to switch languages for this session."});
}
void panel(HDC dc){
    RECT r;GetClientRect(root,&r);fill(dc,r,bg);
    DrawIconEx(dc,px(22),px(19),mark,px(52),px(52),0,nullptr,DI_NORMAL);
    label(dc,L"Telegram AutoCaption",rect(87,11,293,39),header,dark,DT_LEFT);
    card(dc,rect(88,52,62,20),tint,tint,6);
    label(dc,L"v1.0.1",rect(88,51,62,21),small,deep,DT_CENTER);
    label(dc,tr(L"نام ویدئو، بدون پسوند",L"Captions from filenames"),rect(158,46,221,30),body,dim,persian?DT_LEFT|DT_RTLREADING:DT_LEFT);
    if(showHelp){instructions(dc);return;}
    card(dc,rect(22,91,556,92),white,line);
    label(dc,tr(L"ویدئوها را اینجا رها کنید",L"Drop videos here"),place(26,104,293,32),bold,dark,center());
    label(dc,tr(L"ارسال بلافاصله آغاز می‌شود",L"Sending starts immediately"),place(26,136,293,30),body,dim,center());
    auto step=[&](int i,const wchar_t* text){
        int y=198+35*(i-1);
        card(dc,place(26,y+2,26,26),tint,tint,13);
        label(dc,number(i),place(26,y+1,26,26),medium,deep,DT_CENTER);
        label(dc,text,place(63,y,515,30),body,dark,direction());
    };
    step(1,tr(L"فقط چت مقصد را در تلگرام باز بگذارید.",L"Keep only the destination chat open in Telegram."));
    step(2,tr(L"کادر پیام خالی و حالت فشرده فعال باشد.",L"Empty the message field and enable video compression."));
    step(3,tr(L"فایل‌ها را روی این پنجره بکشید. تأیید لازم نیست.",L"Drop videos here to send them without confirmation."));
    card(dc,rect(22,313,556,202),white,line);
    label(dc,tr(L"صف ویدئوها",L"Video queue"),place(40,315,164,42),bold,dark,direction());
    wstring state;
    if(e.list.empty())state=tr(L"بدون فایل",L"No files");
    else if(e.failed)state=tr(L"متوقف شد",L"Stopped");
    else if(e.index>=e.list.size())state=tr(L"پایان صف",L"Complete");
    else state=tr(L"نوبت ",L"Video ")+number(e.index+1)+tr(L" از ",L" of ")+number(e.list.size());
    label(dc,state,rect(205,315,190,42),medium,e.busy()?teal:dim,center());
    fill(dc,rect(24,357,552,1),line);
    if(e.list.empty()){
        label(dc,tr(L"هر فایل در یک پست جداگانه ارسال می‌شود.",L"Each video goes in a separate post."),rect(29,374,542,31),body,dim,center());
        label(dc,L"Video.12.mp4     →     Video.12",rect(29,405,542,30),body,teal,DT_CENTER);
    }
    fill(dc,rect(24,451,552,1),line);
    label(dc,e.statusText(),rect(33,458,534,48),body,e.failed?RGB(160,58,44):deep,center());
    label(dc,tr(L"تا پایان صف، پنجره را عوض نکنید. توقف با Esc",L"Keep Telegram in front. Press Esc to stop."),place(24,562,408,34),small,dim,direction());
}
void row(HDC dc,const DRAWITEMSTRUCT& d){
    if(d.itemID>=e.list.size()){fill(dc,d.rcItem,white);return;}
    const auto &v=e.list[d.itemID];
    bool done=d.itemID<e.index, next=d.itemID==e.index;
    RECT r=d.rcItem;const int a=r.left,b=r.right;
    fill(dc,r,next?tint:((d.itemState&ODS_SELECTED)?pale:white));
    r.left=persian?b-px(55):a+px(8);r.right=persian?b-px(8):a+px(55);
    label(dc,number(d.itemID+1),r,medium,next?deep:dim,DT_CENTER);
    r.left=persian?a+px(7):b-px(57);r.right=persian?a+px(57):b-px(7);
    label(dc,v.ext,r,small,done?dim:teal,DT_CENTER);
    r.left=a+px(persian?69:57);r.right=b-px(persian?57:69);
    label(dc,v.caption,r,next?medium:body,done?dim:dark,(persian?DT_RIGHT:DT_LEFT)|(isRtl(v.caption)?DT_RTLREADING:0));
    if(keyboardFocus&&(d.itemState&ODS_FOCUS)&&GetFocus()==rows)DrawFocusRect(dc,&d.rcItem);
}
void drawControl(const DRAWITEMSTRUCT& d) {
    if(d.CtlID==Entries){row(d.hDC,d);return;}
    auto dc=d.hDC; RECT r=d.rcItem;
    bool down=d.itemState&ODS_SELECTED,disabled=d.itemState&ODS_DISABLED;
    if(d.CtlID==Farsi||d.CtlID==English){
        fill(dc,r,bg);
        const bool fa=d.CtlID==Farsi;
        const int offset=px(down?2:0);
        DrawIconEx(dc,offset,offset,flags[(fa?0:2)+(persian==fa)],r.right-2*offset,r.bottom-2*offset,0,nullptr,DI_NORMAL);
        if(keyboardFocus&&(d.itemState&ODS_FOCUS)&&!(d.itemState&ODS_NOFOCUSRECT))DrawFocusRect(dc,&r);
        return;
    }
    if(d.CtlID==KeyMode){
        fill(dc,r,bg);
        int left=persian?528:8;
        auto box=rect(left,6,20,20);
        card(dc,box,e.ctrlEnter?teal:white,e.ctrlEnter?teal:dim,4);
        if(e.ctrlEnter){
            auto pen=CreatePen(PS_SOLID,px(2),white);
            auto old=SelectObject(dc,pen);
            MoveToEx(dc,px(left+4),px(15),nullptr);
            LineTo(dc,px(left+9),px(20));LineTo(dc,px(left+16),px(11));
            SelectObject(dc,old);DeleteObject(pen);
        }
        if(persian)r.right-=px(38);else r.left+=px(38);
        label(dc,tr(L"در تلگرام من، کلید ارسال Ctrl+Enter است",L"I use Ctrl+Enter to send in Telegram"),r,body,disabled?dim:dark,direction());
        if(keyboardFocus&&(d.itemState&ODS_FOCUS))DrawFocusRect(dc,&r);
        return;
    }
    if(d.CtlID==ClearQueue){
        fill(dc,r,white);
        card(dc,r,disabled?bg:down?deep:tint,disabled?line:down?deep:RGB(152,211,200),8);
        label(dc,tr(L"خالی کردن صف",L"Clear queue"),r,medium,disabled?RGB(126,145,150):down?white:deep,center());
        if(keyboardFocus&&(d.itemState&ODS_FOCUS)&&!(d.itemState&ODS_NOFOCUSRECT)){
            InflateRect(&r,-px(4),-px(4));DrawFocusRect(dc,&r);
        }
        return;
    }
    const bool add=d.CtlID==Add,stop=d.CtlID==Stop;
    fill(dc,r,add?white:bg);
    wchar_t t[256]={};GetWindowTextW(d.hwndItem,t,256);
    COLORREF normal=add?teal:stop?RGB(165,64,50):white;
    auto color=disabled?pale:(down?deep:normal);
    card(dc,r,color,disabled||d.CtlID==Help?line:color,9);
    label(dc,t,r,medium,disabled?RGB(125,141,143):d.CtlID==Help&&!down?deep:white,center());
    if(keyboardFocus&&(d.itemState&ODS_FOCUS)&&!(d.itemState&ODS_NOFOCUSRECT)){
        InflateRect(&r,-px(4),-px(4));DrawFocusRect(dc,&r);
    }
}
void pick(){
    if(e.busy())return;
    e.choosing=true;
    vector<wchar_t> b(1024*256,0);
    OPENFILENAMEW p{sizeof(p)};
    p.hwndOwner=root;
    p.lpstrTitle=tr(L"انتخاب و ارسال خودکار",L"Choose videos to send automatically");
    p.lpstrFile=b.data();p.nMaxFile=(DWORD)b.size();
    p.lpstrFilter=tr(L"ویدئوها\0*.mp4;*.mkv;*.mov;*.webm;*.avi;*.m4v;*.mpeg;*.mpg;*.3gp;*.3g2;*.wmv;*.flv;*.m2ts;*.mts;*.ts;*.ogv;*.vob;*.qt;*.m2v;*.mxf;*.asf;*.f4v\0همهٔ فایل‌ها\0*.*\0\0",
        L"Video\0*.mp4;*.mkv;*.mov;*.webm;*.avi;*.m4v;*.mpeg;*.mpg;*.3gp;*.3g2;*.wmv;*.flv;*.m2ts;*.mts;*.ts;*.ogv;*.vob;*.qt;*.m2v;*.mxf;*.asf;*.f4v\0All files\0*.*\0\0");
    p.Flags=OFN_EXPLORER|OFN_ENABLESIZING|OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_ALLOWMULTISELECT|OFN_NOCHANGEDIR|OFN_DONTADDTORECENT;
    BOOL ok=GetOpenFileNameW(&p);e.choosing=false;
    if(!ok){
        if(CommDlgExtendedError())notice(tr(L"انتخاب فایل انجام نشد. ویدئوها را روی پنجره بکشید.",L"Could not select files. Drop videos on the window."),true);
        return;
    }
    wstring folder=b.data();auto item=b.data()+folder.size()+1;
    vector<Video> v;
    bool single=!*item;
    if(folder.back()!=L'\\' && !single)folder+=L'\\';
    do{
        Video file;
        if(!parseName(single?folder:folder+item,file)){
            notice(tr(L"فقط فایل‌های ویدئویی را انتخاب کنید.",L"Choose video files only."),true);return;
        }
        v.emplace_back(std::move(file));
        if(single)break;
        item+=wcslen(item)+1;
    }while(*item);
    e.start(std::move(v));
}
HWND control(const wchar_t* cls,int id,const wchar_t* name,DWORD style,RECT r){
    auto h=CreateWindowExW(0,cls,name,WS_VISIBLE|WS_CHILD|WS_TABSTOP|style,r.left,r.top,r.right-r.left,r.bottom-r.top,root,(HMENU)(INT_PTR)id,instance,nullptr);
    SendMessageW(h,WM_SETFONT,(WPARAM)body,FALSE);return h;
}
void applyLanguage(){
    auto update=[](int id, const wchar_t* title,RECT r){
        HWND item=GetDlgItem(root,id);
        SetWindowTextW(item,title);
        SetWindowPos(item,nullptr,r.left,r.top,r.right-r.left,r.bottom-r.top,SWP_NOZORDER|SWP_NOACTIVATE);
    };
    update(Add,tr(L"انتخاب و ارسال خودکار",L"Choose and send"),place(330,113,228,48));
    update(ClearQueue,tr(L"خالی کردن صف",L"Clear queue"),place(420,319,146,32));
    update(Stop,tr(L"توقف صف",L"Stop queue"),place(452,562,126,36));
    update(Help,showHelp?tr(L"بازگشت",L"Back"):tr(L"راهنما",L"Help"),rect(392,27,74,38));
    for(int id:{KeyMode,Stop,Add,ClearQueue})ShowWindow(GetDlgItem(root,id),showHelp?SW_HIDE:SW_SHOWNA);
    SetWindowTextW(GetDlgItem(root,KeyMode),tr(L"ارسال با Ctrl+Enter",L"Send with Ctrl+Enter"));
    SetWindowTextW(GetDlgItem(root,Farsi),tr(L"فارسی، زبان فعال",L"فارسی"));
    SetWindowTextW(GetDlgItem(root,English),tr(L"English",L"English, selected"));
    KillTimer(toast,7);ShowWindow(toast,SW_HIDE);
    refreshView();
    RedrawWindow(root,nullptr,nullptr,RDW_INVALIDATE|RDW_ALLCHILDREN|RDW_UPDATENOW);
}
void setup(HWND h){
    root=h;e.owner=h;
    control(L"BUTTON",Add,L"",BS_OWNERDRAW,rect(330,113,228,48));
    control(L"BUTTON",ClearQueue,L"",BS_OWNERDRAW,rect(420,319,146,32));
    rows=control(L"LISTBOX",Entries,L"",LBS_OWNERDRAWFIXED|LBS_NODATA|LBS_NOINTEGRALHEIGHT|LBS_NOTIFY|WS_VSCROLL,rect(25,359,550,91));
    SendMessageW(rows,LB_SETITEMHEIGHT,0,px(30));
    control(L"BUTTON",KeyMode,L"",BS_OWNERDRAW,rect(22,522,556,34));
    control(L"BUTTON",Stop,L"",BS_OWNERDRAW,rect(452,562,126,36));
    control(L"BUTTON",Help,L"",BS_OWNERDRAW,rect(392,27,74,38));
    HWND tips=CreateWindowExW(WS_EX_TOPMOST,TOOLTIPS_CLASSW,nullptr,WS_POPUP|TTS_ALWAYSTIP|TTS_NOPREFIX,
        CW_USEDEFAULT,CW_USEDEFAULT,CW_USEDEFAULT,CW_USEDEFAULT,h,nullptr,instance,nullptr);
    auto langButton=[&](int id,int x,const wchar_t *title){
        HWND b=control(L"BUTTON",id,title,BS_OWNERDRAW,rect(x,22,48,48));
        TOOLINFOW tip{sizeof(tip)};
        tip.uFlags=TTF_SUBCLASS|TTF_IDISHWND;tip.hwnd=h;tip.uId=(UINT_PTR)b;tip.lpszText=const_cast<wchar_t*>(title);
        SendMessageW(tips,TTM_ADDTOOLW,0,(LPARAM)&tip);
    };
    langButton(Farsi,477,L"فارسی");
    langButton(English,530,L"English");
    applyLanguage();
    auto drop=new VideoDrop([](vector<Video> items,bool ok){
        if(e.busy()||e.choosing){notice(tr(L"صف قبلی هنوز تمام نشده است.",L"Wait until the current queue finishes."),true);return;}
        if(!ok){notice(tr(L"فقط ویدئوها را روی پنجره رها کنید.",L"Drop video files only."),true);return;}
        if(showHelp){showHelp=false;applyLanguage();}
        e.start(std::move(items));
    });
    if(FAILED(RegisterDragDrop(h,drop)))DragAcceptFiles(h,TRUE);
    drop->Release();
    refreshView();

}
LRESULT CALLBACK proc(HWND h,UINT m,WPARAM wp,LPARAM lp) {
    switch(m){
    case WM_CREATE:setup(h);return 0;
    case WM_MEASUREITEM:((MEASUREITEMSTRUCT*)lp)->itemHeight=px(30);return TRUE;
    case WM_DRAWITEM:drawControl(*(DRAWITEMSTRUCT*)lp);return TRUE;
    case WM_ERASEBKGND:return 1;
    case WM_CTLCOLORLISTBOX:SetBkColor((HDC)wp,white);return (LRESULT)surface;
    case WM_PAINT:{
        PAINTSTRUCT p;HDC dc=BeginPaint(h,&p); RECT rc;GetClientRect(h,&rc);
        HDC mem=CreateCompatibleDC(dc);auto bmp=CreateCompatibleBitmap(dc,rc.right,rc.bottom);
        auto prev=SelectObject(mem,bmp);panel(mem);BitBlt(dc,0,0,rc.right,rc.bottom,mem,0,0,SRCCOPY);
        SelectObject(mem,prev);DeleteDC(mem);DeleteObject(bmp);EndPaint(h,&p);return 0;
    }
    case WM_TIMER:

        if(wp==2)e.tick();
        return 0;

    case WM_RENDERFORMAT:e.render((UINT)wp);return 0;
    case WM_RENDERALLFORMATS:{
        if(e.pending){ClipGuard guard(h);if(guard.open&&GetClipboardOwner()==h)e.render(e.renderFmt);}
        return 0;
    }
    case WM_DROPFILES:{
        HDROP drop=(HDROP)wp;vector<Video> v;
        auto good=readDrop(drop,v);DragFinish(drop);
        if(e.busy()){notice(tr(L"صف قبلی هنوز تمام نشده است.",L"Wait until the current queue finishes."),true);return 0;}
        if(good&&showHelp){showHelp=false;applyLanguage();}
        if(good)e.start(std::move(v));else notice(tr(L"فقط ویدئوها را روی پنجره رها کنید.",L"Drop video files only."),true);
        return 0;
    }
    case WM_COMMAND:
        if(LOWORD(wp)==ClearQueue && HIWORD(wp)==BN_CLICKED){
            KillTimer(toast,7);
            ShowWindow(toast,SW_HIDE);
            e.clearQueue();
            return 0;
        }
        if(LOWORD(wp)==Stop)e.cancel();
        if(e.busy())return 0;
        if((LOWORD(wp)==Farsi||LOWORD(wp)==English)&&HIWORD(wp)==BN_CLICKED){
            persian=LOWORD(wp)==Farsi;
            applyLanguage();return 0;
        }
        if(LOWORD(wp)==KeyMode){e.ctrlEnter=!e.ctrlEnter;InvalidateRect(GetDlgItem(h,KeyMode),nullptr,FALSE);}
        if(LOWORD(wp)==Add)pick();
        if(LOWORD(wp)==Help){showHelp=!showHelp;applyLanguage();}
        return 0;
    case WM_DESTROY:
        RevokeDragDrop(h);e.closeRun();
        DestroyWindow(toast);PostQuitMessage(0);return 0;
    }
    return DefWindowProcW(h,m,wp,lp);
}
int run(HINSTANCE mod,int show){
    instance=mod;
    persian=persianUI(GetUserDefaultUILanguage());
    auto gate=CreateMutexW(nullptr,FALSE,L"Local\\TelegramAutoCaption_1_Desktop");
    if(gate && GetLastError()==ERROR_ALREADY_EXISTS){
        auto old=FindWindowW(Class,nullptr);
        if(old){ShowWindow(old,SW_RESTORE);SetForegroundWindow(old);}
        CloseHandle(gate);return 0;
    }
    INITCOMMONCONTROLSEX init{sizeof(init),ICC_STANDARD_CLASSES};
    InitCommonControlsEx(&init);
    SetProcessDPIAware();
    RECT area;SystemParametersInfoW(SPI_GETWORKAREA,0,&area,0);
    HDC screen=GetDC(nullptr);scale=GetDeviceCaps(screen,LOGPIXELSY)/96.;ReleaseDC(nullptr,screen);
    scale=std::min({scale,(area.bottom-area.top-80.)/H,(area.right-area.left-40.)/W});
    scale=std::max(scale,.75);
    body=type(15);medium=type(15,600);bold=type(17,700);small=type(13);header=type(22,700);
    surface=CreateSolidBrush(white);
    mark=(HICON)LoadImageW(mod,MAKEINTRESOURCEW(1),IMAGE_ICON,px(52),px(52),LR_DEFAULTCOLOR);
    for(int i=0;i<4;i++)flags[i]=(HICON)LoadImageW(mod,MAKEINTRESOURCEW(2+i),IMAGE_ICON,px(48),px(48),LR_DEFAULTCOLOR);
    WNDCLASSEXW wc{sizeof(wc)};
    wc.hInstance=mod;wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);
    wc.hIcon=LoadIconW(mod,MAKEINTRESOURCEW(1));wc.hIconSm=(HICON)LoadImageW(mod,MAKEINTRESOURCEW(1),IMAGE_ICON,GetSystemMetrics(SM_CXSMICON),GetSystemMetrics(SM_CYSMICON),LR_DEFAULTCOLOR);
    wc.lpfnWndProc=proc;wc.lpszClassName=Class;
    if(!RegisterClassExW(&wc))return 1;
    wc.lpfnWndProc=toastProc;wc.lpszClassName=ToastClass;
    RegisterClassExW(&wc);
    toast=CreateWindowExW(WS_EX_TOPMOST|WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE|WS_EX_TRANSPARENT,
        ToastClass,L"",WS_POPUP,0,0,10,10,nullptr,nullptr,mod,nullptr);
    DWORD style=WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX|WS_CLIPCHILDREN;
    RECT r=rect(0,0,W,H);AdjustWindowRectEx(&r,style,FALSE,0);
    int w=r.right-r.left,h=r.bottom-r.top;
    auto ole=OleInitialize(nullptr);
    root=CreateWindowExW(0,Class,AppName,style,(area.left+area.right-w)/2,(area.top+area.bottom-h)/2,
            w,h,nullptr,nullptr,mod,nullptr);
    if(!root)return 2;
    ShowWindow(root,show);UpdateWindow(root);
    MSG msg;
    while(GetMessageW(&msg,nullptr,0,0)>0){
        if(msg.message==WM_LBUTTONDOWN)keyboardFocus=false;
        if(msg.message==WM_KEYDOWN&&msg.wParam==VK_TAB)keyboardFocus=true;
        if(msg.message==WM_KEYDOWN&&msg.wParam==VK_ESCAPE&&showHelp){
            showHelp=false;applyLanguage();continue;
        }
        if(msg.message==WM_KEYDOWN && msg.wParam==VK_RETURN && IsChild(root,msg.hwnd)){
            if(msg.hwnd!=rows)SendMessageW(msg.hwnd,BM_CLICK,0,0);
            continue;
        }
        if(!IsDialogMessageW(root,&msg)){TranslateMessage(&msg);DispatchMessageW(&msg);}
    }
    for(auto font:{body,medium,bold,small,header})DeleteObject(font);
    DeleteObject(surface);DestroyIcon(mark);
    for(auto icon:flags)if(icon)DestroyIcon(icon);
    if(SUCCEEDED(ole))OleUninitialize();
    if(gate)CloseHandle(gate);
    return 0;
}
}
int WINAPI wWinMain(HINSTANCE h,HINSTANCE,LPWSTR,int show){return cy::run(h,show);}
