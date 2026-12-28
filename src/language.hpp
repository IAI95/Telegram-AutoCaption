#pragma once
namespace cy {
// Keep both versions until paint time so a language change also translates
// the most recent status without changing any data in the queue.
inline bool persian = false;
inline bool persianUI(unsigned language) {return (language & 0x3ffu)==0x29u;}
struct Text {
    const wchar_t *fa=nullptr,*en=nullptr;
    const wchar_t* get() const {return persian?fa:en;}
};
inline const wchar_t* tr(const wchar_t *fa,const wchar_t *en) {
    return persian?fa:en;
}
}
