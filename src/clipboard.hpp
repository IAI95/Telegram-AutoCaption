#pragma once
#include <windows.h>
#include <shlobj.h>
#include <shellapi.h>
#include <cstring>
#include "media.hpp"
namespace cy {
struct ClipGuard {
    bool open;
    explicit ClipGuard(HWND h):open(!!OpenClipboard(h)){}
    ~ClipGuard(){ if(open) CloseClipboard(); }
    ClipGuard(const ClipGuard&)=delete;
};
inline HGLOBAL block(const void* src, size_t size) {
    auto h=GlobalAlloc(GMEM_MOVEABLE|GMEM_ZEROINIT,size);
    if(!h) return nullptr;
    auto p=GlobalLock(h);
    if(!p) {GlobalFree(h);return nullptr;}
    if(src) memcpy(p,src,size);
    GlobalUnlock(h);
    return h;
}
inline bool put(UINT fmt,HGLOBAL data) {
    if(!data) return false;
    if(SetClipboardData(fmt,data)) return true;
    GlobalFree(data);
    return false;
}
inline HGLOBAL fileBlock(const vector<Video>& files, int one=-1) {
    size_t units=1;
    const size_t a=one<0?0:one,b=one<0?files.size():a+1;
    if(a>=b||b>files.size()) return nullptr;
    for(size_t i=a;i<b;i++) units+=files[i].path.size()+1;
    auto mem=block(nullptr,sizeof(DROPFILES)+units*sizeof(wchar_t));
    if(!mem) return nullptr;
    auto h=(DROPFILES*)GlobalLock(mem);
    if(!h){GlobalFree(mem);return nullptr;}
    h->pFiles=sizeof(DROPFILES);
    h->fWide=TRUE;
    auto ptr=(wchar_t*)(h+1);
    for(size_t i=a;i<b;i++) {
        const auto& p=files[i].path;
        std::memcpy(ptr,p.c_str(),(p.size()+1)*sizeof(wchar_t));
        ptr+=p.size()+1;
    }
    *ptr=0;
    GlobalUnlock(mem);return mem;
}
inline bool readDrop(HDROP d,vector<Video>& videos) {
    if(!d)return false;
    auto n=DragQueryFileW(d,0xffffffff,nullptr,0);
    if(!n||n>10000) return false;
    vector<Video> next;
    size_t units=0;
    for(UINT i=0;i<n;++i){
        auto len=DragQueryFileW(d,i,nullptr,0);
        if(!len || len>=32768 || (units+=len)>4000000) return false;
        wstring s(len+1,0);
        if(DragQueryFileW(d,i,&s[0],len+1)!=len)return false;
        s.resize(len);
        Video v;
        if(!parseName(s,v)) return false;
        next.emplace_back(std::move(v));
    }
    videos.swap(next);
    return true;
}
inline bool readable(const Video& item) {
    WIN32_FILE_ATTRIBUTE_DATA a={};
    if(!GetFileAttributesExW(item.path.c_str(),GetFileExInfoStandard,&a))return false;
    return !(a.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && (a.nFileSizeHigh || a.nFileSizeLow);
}
inline void noHistory() {
    DWORD z=0;
    put(RegisterClipboardFormatW(L"CanIncludeInClipboardHistory"),block(&z,sizeof z));
    put(RegisterClipboardFormatW(L"CanUploadToCloudClipboard"),block(&z,sizeof z));
    put(RegisterClipboardFormatW(L"ExcludeClipboardContentFromMonitorProcessing"),block(&z,sizeof z));
}
inline DWORD process(HWND h) {
    DWORD pid=0;
    if(h)GetWindowThreadProcessId(h,&pid);
    return pid;
}
// Keep common Win32 clipboard formats in memory only, until the end of the run.
class PreviousClip {
    struct Item{ UINT format; HGLOBAL data; };
    vector<Item> items;
    bool captured=false;
public:
    void discard(){
        for(auto &i:items)if(i.data)GlobalFree(i.data);
        items.clear();captured=false;
    }
    ~PreviousClip(){discard();}
    bool save(HWND h){
        discard();
        ClipGuard guard(h);if(!guard.open)return false;
        UINT formats[]={CF_HDROP,RegisterClipboardFormatW(CFSTR_PREFERREDDROPEFFECT),CF_UNICODETEXT,
             RegisterClipboardFormatW(L"HTML Format"),RegisterClipboardFormatW(L"Rich Text Format"),
             RegisterClipboardFormatW(L"PNG"),CF_DIBV5,CF_DIB};
        SIZE_T remain=48u*1024*1024;
        for(auto f:formats){
            if(!f||!IsClipboardFormatAvailable(f))continue;
            HANDLE mem=GetClipboardData(f);
            if(!mem)continue;
            SIZE_T bytes=GlobalSize(mem);
            if(!bytes||bytes>remain)continue;
            auto ptr=GlobalLock(mem);if(!ptr)continue;
            auto copy=block(ptr,bytes);
            GlobalUnlock(mem);
            if(copy){items.push_back({f,copy});remain-=bytes;}
        }
        captured=true;return true;
    }
    void restore(HWND h,DWORD pid,DWORD lastVerified){
        if(captured){
            ClipGuard guard(h);
            if(guard.open && (GetClipboardOwner()==h || (pid&&process(GetClipboardOwner())==pid&&
                GetClipboardSequenceNumber()==lastVerified)) && EmptyClipboard()){
                for(auto &i:items){put(i.format,i.data);i.data=nullptr;}
                if(!items.empty())noHistory();
            }
        }
        discard();
    }
};
}
