#pragma once
#include "language.hpp"
#include <string>
#include <vector>
#include <cwctype>
#include <algorithm>
namespace cy {
using std::wstring;
using std::vector;
struct Video {
    wstring path, caption, ext;
};
inline bool parseName(const wstring &path, Video &out) {
    auto begin = path.find_last_of(L"/\\");
    const auto name = path.substr(begin == wstring::npos ? 0 : begin+1);
    const auto pos = name.rfind(L'.');
    if (!pos || pos == wstring::npos || pos+1 >= name.size()) return false;
    wstring e = name.substr(pos+1);
    for (auto &c : e) {
        if (c >= L'A' && c <= L'Z') c += 32;
    }
    static const wchar_t* const types[] = {
        L"mp4",L"mkv",L"mov",L"webm",L"avi",L"m4v",L"mpeg",L"mpg",
        L"3gp",L"3g2",L"wmv",L"flv",L"m2ts",L"mts",L"ts",L"ogv",
        L"vob",L"qt",L"m2v",L"mxf",L"asf",L"f4v"
    };
    bool accept=false;
    for (auto type : types) if (e==type) {accept=true;break;}
    if (!accept) return false;
    wstring caption = name.substr(0,pos);
    if (caption.size()>1024 || caption.find_first_not_of(L" \t\r\n") == wstring::npos) return false;
    for (auto c : caption) if (c < 32 || c==0x2028 || c==0x2029) return false;
    for (auto &c : e) if(c>=L'a'&&c<=L'z') c-=32;
    out = {path, caption, e};
    return true;
}
inline wstring number(size_t n) {
    wstring s;
    do { s.insert(s.begin(), static_cast<wchar_t>((persian?0x6f0:0x30) + (n%10))); n/=10; } while(n);
    return s;
}
inline bool isRtl(const wstring &s) {
    for(auto c:s){
        if ((c>=0x590 && c<0x900) || c==0x200f) return true;
        if ((c>=L'a'&&c<=L'z') || (c>=L'A'&&c<=L'Z')) return false;
    }
    return false;
}
}
