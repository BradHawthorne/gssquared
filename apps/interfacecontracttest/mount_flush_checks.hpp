#pragma once
#include "../../src/a2gspu_mount_flush.hpp"

namespace mount_flush_checks {
template<class Check>
void run(Check check) {
    using Result = FloppyWrite;
    int calls = 0;
    auto save = [&](int slot, int drive) {
        ++calls;
        check(slot == 6 && drive == 0);
        return Result::Image;
    };
    for (auto bad : {"", "s6", "s0d1", "s8d1", "s6d0", "s6d3", "s06d1", "S6d1", "s6d1 x", "s6d1 "})
        check(std::string_view(a2mount::flush(bad, {}, save)) == "status=FAIL mount-flush-parse");
    check(calls == 0);
    for (int mask = 0; mask < 16; ++mask) {
        a2writeback::Policy policy{bool(mask&1), bool(mask&2), bool(mask&4), bool(mask&8)};
        const std::string_view reply = a2mount::flush("s6d1", policy, save);
        check(reply == (mask < 4 ? "status=OK mount flush changed=1 output=image"
                                : "status=FAIL mount-flush-suppressed"));
    }
    check(calls == 4);
    auto test = [&](Result outcome, std::string_view expected) {
        std::string_view reply = a2mount::flush("s5d2", {}, [&](int slot, int drive) {
            check(slot == 5 && drive == 1);
            return outcome;
        });
        check(reply == expected);
    };
    test(Result::UnknownDrive, "status=FAIL mount-flush-no-drive");
    test(Result::Unsupported, "status=FAIL mount-flush-unsupported");
    test(Result::Empty, "status=FAIL mount-flush-no-media");
    test(Result::Protected, "status=FAIL mount-flush-write-protected");
    test(Result::Unchanged, "status=OK mount flush changed=0 output=none");
    test(Result::Sidecar, "status=OK mount flush changed=1 output=sidecar");
    test(Result::Failed, "status=FAIL mount-flush-write-failed");
}
}
