#pragma once
#include "../../src/a2gspu_block_capture.hpp"
#include <cstdio>
#include <iostream>

namespace block_capture_checks {
inline int run() {
    int failures = 0;
    auto check = [&](bool pass, const char *label) {
        std::cout << (pass ? "PASS " : "FAIL ") << "block capture: " << label << '\n';
        if (!pass) ++failures;
    };

    uint16_t limit = 17;
    check(a2block::parse_limit(nullptr, limit) && limit == 0, "unset preserves legacy mode");
    check(a2block::parse_limit("1", limit) && limit == 1, "minimum");
    check(a2block::parse_limit("65535", limit) && limit == 65535, "full 16-bit length");
    for (auto bad : {"", "0", "-1", "+1", " 1", "1 ", "512x", "0x400", "65536", "99999999999999999"}) {
        if (a2block::parse_limit(bad, limit)) {
            std::cerr << "accepted invalid capture limit '" << bad << "'\n";
            ++failures;
        }
    }
    check(limit == 65535, "invalid limits leave configuration intact");

    // Distinguish validity checks from actual peeks. Neither may run past the cap.
    unsigned probes, reads;
    auto sample = [&](uint16_t start, uint16_t len, uint16_t cap, int hole = -1) {
        probes = reads = 0;
        return a2block::fields(start, len, cap,
            [&](uint16_t p) { ++probes; return int(p) != hole; },
            [&](uint16_t p) { ++reads; return uint8_t(p); });
    };
    auto data = [](unsigned n) {
        std::string s = "\"data\":\"";
        char byte[3];
        for (unsigned i = 0; i < n; ++i) {
            std::snprintf(byte, sizeof byte, "%02x", i % 256);
            s += byte;
        }
        return s + "\"";
    };

    check(sample(0, 1024, 0, 511) == data(512) && !probes && reads == 512,
          "default keeps original prefix and omits metadata");
    check(sample(0, 3, 0) == data(3) && !probes && reads == 3, "legacy short transfer");
    check(sample(0, 0, 17) == R"("data":"","captured_len":0,"truncated":false)" && !probes && !reads,
          "zero request touches no memory");
    for (unsigned len : {512u, 513u, 1024u, 2002u, 65535u}) {
        const auto expected = data(len) + ",\"captured_len\":" + std::to_string(len) + ",\"truncated\":false";
        check(sample(0, len, 65535) == expected && reads == len && probes == len,
              "all requested bytes in order");
    }
    check(sample(0, 1024, 512, 512) == data(512) +
          R"(,"captured_len":512,"truncated":true,"truncation_reason":"limit")"
          && reads == 512 && probes == 512, "explicit cap reports truncation without lookahead");
    check(sample(0xfffe, 4, 4) == R"("data":"feff0001","captured_len":4,"truncated":false)"
          && reads == 4 && probes == 4, "16-bit address wrap");
    check(sample(0xfffe, 8, 4, 0) ==
          R"("data":"feff","captured_len":2,"truncated":true,"truncation_reason":"unreadable")"
          && reads == 2 && probes == 3, "stop before an unreadable byte even across wrap");
    check(sample(0, 1, 1, 0) ==
          R"("data":"","captured_len":0,"truncated":true,"truncation_reason":"unreadable")"
          && !reads && probes == 1, "unreadable first byte never yields a placeholder");
    return failures;
}
}
