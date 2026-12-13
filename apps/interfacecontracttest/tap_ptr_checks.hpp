#pragma once
#include "../../src/a2gspu_tap_ptrs.hpp"
#include <iostream>
#include <string>

namespace tap_ptr_checks {
inline int run() {
    int failures = 0;
    auto check = [&](bool good, const std::string &what) {
        if (!good) {
            ++failures;
            std::cerr << "FAIL tap pointer fields " << what << '\n';
        }
    };
    a2tap_ptrs::Fields fields;
    check(!fields.set("n@00,N@0xFf,another@0X00ff,abcdefghijklmno@1"), "legal names and addresses");
    auto unchanged = [&]() {
        return fields.count == 4 && std::string(fields.items[0].name) == "n" && fields.items[0].zp == 0 &&
               std::string(fields.items[1].name) == "N" && fields.items[1].zp == 255 &&
               std::string(fields.items[2].name) == "another" && fields.items[2].zp == 255 &&
               std::string(fields.items[3].name) == "abcdefghijklmno" && fields.items[3].zp == 1;
    };
    check(unchanged(), "case-sensitive keys, zero and FF, same-address aliases");
    auto reject = [&](const std::string &s) {
        check(fields.set(s.c_str()) && unchanged(), "reject atomically: " + s);
    };
    for (auto name : {"event", "frame", "cycles", "ts_ms", "ts_wall", "op",
                      "pc", "a", "x", "y", "sp", "operands"})
        reject(std::string("first@22,") + name + "@40");
    for (auto bad : {"", "one@1,one@2", "one@1,bad", "p@1,", ",p@1", "p@1,,q@2", "p", "@0",
                     "bad\"key@00", "bad\\key@00", "bad\nkey@00", "bad key@00", "bad\x80@0",
                     "abcdefghijklmnop@1", "p@@0", "p@", "p@0x", "p@-1", "p@+1", "p@2g", "p@100",
                     "p@ff ", "p@10000000000000000"})
        reject(bad);
    reject("p@" + std::string(600, '0') + "1,op@1");
    std::string full;
    for (int i = 0; i < 16; ++i) full += (i ? ",k" : "k") + std::to_string(i) + "@10";
    reject(full + ",more@20");
    check(!fields.set(full.c_str()) && fields.count == 16 && fields.items[15].zp == 16, "capacity");
    check(!fields.set("new@24") && fields.count == 1 && fields.items[0].zp == 36, "replacement");
    check(!fields.set(nullptr) && fields.count == 0, "unset");
    return failures;
}
} // namespace tap_ptr_checks
