#pragma once
#include <cstdint>
#include <string>

// Passive block-buffer observation. The caller owns the address map, event
// envelope and stream. A zero limit is reserved for the legacy record shape.
namespace a2block {
inline uint16_t capture_limit = 0;

inline bool parse_limit(const char *text, uint16_t &out) {
    if (!text) {
        out = 0;
        return true;
    }
    unsigned value = 0;
    for (; *text; ++text) {
        if (*text < '0' || *text > '9') return false;
        value = value * 10 + unsigned(*text - '0');
        if (value > 65535) return false;
    }
    if (!value) return false;
    out = static_cast<uint16_t>(value);
    return true;
}

template<class Readable, class Peek>
std::string fields(uint16_t start, uint16_t requested, uint16_t limit,
                   Readable readable, Peek peek) {
    const unsigned cap = limit ? limit : 512u;
    const unsigned count = requested < cap ? requested : cap;
    std::string result = "\"data\":\"";
    result.reserve(2 * count + 96);
    constexpr char hex[] = "0123456789abcdef";
    unsigned i = 0;
    for (; i < count; ++i) {
        // These buffers use bank-local 16-bit addresses. Never roll into bank 1.
        const uint16_t address = static_cast<uint16_t>(start + i);
        if (limit && !readable(address)) break;
        const uint8_t value = peek(address);
        result += hex[value >> 4];
        result += hex[value & 15];
    }
    result += '"';
    if (limit) {
        result += ",\"captured_len\":" + std::to_string(i);
        result += i == requested ? ",\"truncated\":false" : ",\"truncated\":true";
        if (i != requested)
            result += i < count ? ",\"truncation_reason\":\"unreadable\""
                                : ",\"truncation_reason\":\"limit\"";
    }
    return result;
}
}
