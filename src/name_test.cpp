#include "media.hpp"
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
    std::cout << "16 checks passed.\n";
}
