#pragma once
#include <algorithm>
#include <cstdint>
#include <cwchar>
#include <string_view>

namespace cy {
namespace caption_detail {
inline bool emojiBase(std::uint32_t cp) {
    struct Range { std::uint32_t first,last; };
    static constexpr Range ranges[] = {
#include "emoji_ranges.inc"
    };
    const auto end = ranges + sizeof(ranges)/sizeof(*ranges);
    auto i = std::lower_bound(ranges,end,cp,
        [](Range r, std::uint32_t c){return r.last<c;});
    return i!=end && i->first<=cp;
}

// Windows wchar_t carries UTF-16 code units. The portable tests also use UTF-32.
inline std::uint32_t takeScalar(std::wstring_view& text) {
    std::uint32_t first = text.front();
    text.remove_prefix(1);
    if constexpr(sizeof(wchar_t)==2) {
        if(first>=0xD800 && first<=0xDBFF && !text.empty()) {
            std::uint32_t second=text.front();
            if(second>=0xDC00 && second<=0xDFFF) {
                text.remove_prefix(1);
                return 0x10000 + ((first-0xD800)<<10) + (second-0xDC00);
            }
        }
    }
    return first;
}
inline bool hasSelector(std::wstring_view s) {
    return !s.empty() && (s.front()==0xFE0E || s.front()==0xFE0F);
}
}

// A Telegram copy may add or omit a presentation selector when serializing
// an emoji. Compare without rewriting the filename, clipboard or caption.
inline bool sameCaption(std::wstring_view wanted,std::wstring_view copied) {
    using namespace caption_detail;
    if(wanted.empty() || copied.empty())return false;
    if(wanted==copied)return true;
    while(!wanted.empty() && !copied.empty()) {
        const auto cp=takeScalar(wanted);
        if(cp!=takeScalar(copied))return false;
        const bool a=hasSelector(wanted), b=hasSelector(copied);
        if(!a && !b)continue;
        if(a && b && wanted.front()==copied.front())continue;
        if(!emojiBase(cp))return false;
        if(a)wanted.remove_prefix(1);
        if(b)copied.remove_prefix(1);
        // Digits, # and * act as emoji bases only in keycap sequences.
        if(cp<128 && (wanted.empty() || wanted.front()!=0x20E3))return false;
    }
    return wanted.empty() && copied.empty();
}

inline bool matchesClipboard(std::wstring_view wanted,const wchar_t *ptr,std::size_t capacity) {
    if(!ptr || !capacity || wanted.empty())return false;
    // Never scan outside CF_UNICODETEXT or accept a truncated prefix.
    const auto limit=std::min(capacity,2*wanted.size()+1);
    const auto end=std::wmemchr(ptr,L'\0',limit);
    return end && sameCaption(wanted,{ptr,static_cast<std::size_t>(end-ptr)});
}
}
