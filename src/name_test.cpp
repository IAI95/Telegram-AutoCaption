#include "media.hpp"
#include "caption.hpp"
#include <cassert>
#include <iostream>
using namespace cy;
int main(){
    Video v;
    assert(parseName(L"D:\\courses.v3\\lesson 1.0.Mp4",v)&&v.caption==L"lesson 1.0");
    assert(parseName(L"لیست/فصل ۲.قسمت ۱.mov",v)&&v.caption==L"فصل ۲.قسمت ۱");
    assert(parseName(L"🎥ـ۱.MKV",v)&&v.caption==L"🎥ـ۱");
    assert(parseName(L"Project   (2026)_[day.4].WebM",v)&&v.caption==L"Project   (2026)_[day.4]");
    assert(parseName(L".hidden.mp4",v)&&v.caption==L".hidden");
    assert(parseName(L"100% & +.mp4.mp4",v)&&v.caption==L"100% & +.mp4");
    assert(parseName(L"C:\\folder.with.suffix\\x.AVI",v)&&v.caption==L"x");
    assert(!parseName(L"x.mpg.txt",v));
    assert(!parseName(L"noExtension",v));
    assert(!parseName(L".mp4",v));
    assert(!parseName(L" .mp4",v));
    assert(!parseName(L"x.avi.exe",v));
    assert(!parseName(L"bag\nfile.mp4",v));
    assert(persianUI(1065) && !persianUI(1033) && !persianUI(1031));
    assert(number(150)==L"150");
    persian=true;
    assert(number(150)==L"۱۵۰");
    const auto match = L"Match 🧤⚽\uFE0F [clip]";
    const auto plain = L"Match 🧤⚽ [clip]";
    assert(parseName(L"Match 🧤⚽\uFE0F [clip].mp4",v) && v.caption==match);
    assert(sameCaption(match,plain) && sameCaption(plain,match));
    assert(sameCaption(L"🧤\uFE0F⚽",L"🧤⚽\uFE0F"));
    assert(sameCaption(L"گل ❤",L"گل ❤️"));
    assert(sameCaption(L"⚽\uFE0E",L"⚽\uFE0F"));
    assert(sameCaption(L"1\uFE0F\u20E3",L"1\u20E3"));
    assert(sameCaption(L"🏳️‍🌈",L"🏳‍🌈"));
    assert(!sameCaption(L"🏳️‍🌈",L"🏳🌈"));
    assert(!sameCaption(L"👍🏽",L"👍"));
    assert(!sameCaption(L"می‌روم",L"میروم"));
    assert(!sameCaption(L"A\uFE0F",L"A"));
    assert(!sameCaption(L"12\uFE0F",L"12"));
    assert(!sameCaption(L"⚽\uFE0F\uFE0F",L"⚽"));
    assert(!sameCaption(match,L"Match 🧤⚽ [cllp]"));
    assert(!sameCaption(match,L"Match 🧤🏀 [clip]"));
    assert(!sameCaption(match,L"Match ⚽ [clip]"));
    assert(!sameCaption(match,L"Match 🧤⚽  [clip]"));
    assert(!sameCaption(match,L"") && !sameCaption(L"",L""));
    assert(!sameCaption(match,L"Match 🧤⚽ [clip]x"));
    constexpr wchar_t contents[]=L"⚽\uFE0F";
    assert(matchesClipboard(L"⚽",contents,3));
    assert(!matchesClipboard(L"⚽",contents,2));
    assert(!matchesClipboard(L"⚽",nullptr,0));
    std::cout << "Filename and caption checks passed.\n";
}
