#pragma once
#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

namespace nova {
inline std::vector<uint16_t> utf16(const std::string& input) {
    std::vector<uint16_t> result;
    for (size_t i = 0; i < input.size();) {
        auto first = static_cast<unsigned char>(input[i++]);
        uint32_t cp;
        unsigned extra;
        if (first < 0x80) { cp = first; extra = 0; }
        else if (first >= 0xc2 && first <= 0xdf) { cp = first & 31; extra = 1; }
        else if (first >= 0xe0 && first <= 0xef) { cp = first & 15; extra = 2; }
        else if (first >= 0xf0 && first <= 0xf4) { cp = first & 7; extra = 3; }
        else throw std::runtime_error("Invalid UTF-8");
        if (i + extra > input.size()) throw std::runtime_error("Truncated UTF-8");
        for (unsigned n = 0; n < extra; ++n) {
            auto c = static_cast<unsigned char>(input[i++]);
            if ((c & 0xc0) != 0x80) throw std::runtime_error("Invalid UTF-8 continuation");
            cp = (cp << 6) | (c & 63);
        }
        if ((extra == 2 && cp < 0x800) || (extra == 3 && cp < 0x10000) ||
            cp > 0x10ffff || (cp >= 0xd800 && cp <= 0xdfff))
            throw std::runtime_error("Invalid Unicode scalar");
        if (cp < 0x10000) result.push_back(static_cast<uint16_t>(cp));
        else {
            cp -= 0x10000;
            result.push_back(static_cast<uint16_t>(0xd800 + (cp >> 10)));
            result.push_back(static_cast<uint16_t>(0xdc00 + (cp & 1023)));
        }
    }
    return result;
}
}
