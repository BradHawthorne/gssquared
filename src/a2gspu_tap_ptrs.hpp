#pragma once

#include <cstdint>
#include <cstring>
#include <string_view>

namespace a2tap_ptrs {

// These become top-level tap.hit keys. Validate a whole replacement before
// publishing any of it so a failed live update cannot change the record shape.
struct Fields {
    struct Field { char name[16]; std::uint8_t zp; };
    static constexpr int capacity = 16;
    Field items[capacity]{};
    int count = 0;

    const char *set(const char *spec) {
        Fields next{};
        if (spec) {
            std::string_view list(spec);
            for (;;) {
                auto comma = list.find(',');
                auto token = list.substr(0, comma);
                auto at = token.find('@');
                if (at == std::string_view::npos || at == 0 || at >= sizeof(Field::name))
                    return "expected NAME@HEXZP with a 1..15 byte name";
                if (next.count == capacity) return "at most 16 fields";
                auto name = token.substr(0, at);
                // Record::key writes a literal. Allow printable ASCII keys
                // without quoting, escapes, whitespace or delimiters.
                for (unsigned char ch : name)
                    if (ch <= ' ' || ch > '~' || ch == '"' || ch == '\\')
                        return "invalid field name";
                constexpr std::string_view fixed[] = {
                    "event", "frame", "cycles", "ts_ms", "ts_wall", "op",
                    "pc", "a", "x", "y", "sp", "operands"
                };
                for (auto key : fixed)
                    if (name == key) return "name reserved by tap.hit";
                for (int i = 0; i < next.count; ++i)
                    if (name == next.items[i].name) return "duplicate field name";

                auto hex = token.substr(at + 1);
                if (hex.substr(0, 2) == "0x" || hex.substr(0, 2) == "0X") hex.remove_prefix(2);
                if (hex.empty()) return "missing zero-page address";
                unsigned address = 0;
                for (char ch : hex) {
                    address *= 16;
                    if (ch >= '0' && ch <= '9') address += ch - '0';
                    else if (ch >= 'A' && ch <= 'F') address += ch - 'A' + 10;
                    else if (ch >= 'a' && ch <= 'f') address += ch - 'a' + 10;
                    else return "invalid hex zero-page address";
                    if (address > 0xff) return "zero-page address exceeds FF";
                }
                Field &out = next.items[next.count++];
                std::memcpy(out.name, name.data(), name.size());
                out.zp = static_cast<std::uint8_t>(address);
                if (comma == std::string_view::npos) break;
                list.remove_prefix(comma + 1);
            }
        }
        *this = next;
        return nullptr;
    }
};

} // namespace a2tap_ptrs
