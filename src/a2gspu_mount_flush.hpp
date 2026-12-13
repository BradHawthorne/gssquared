#pragma once
#include "a2gspu_writeback.hpp"
#include "util/drive_status.hpp"
#include <string_view>

// One explicit operation on a stopped guest. Only the drive is selected here.
// Neither a path argument nor a save-and-eject fallback is allowed.
namespace a2mount {
template<class Flush>
const char *flush(std::string_view target, const a2writeback::Policy &policy, Flush save) {
    if (target.size() != 4 || target[0] != 's' || target[1] < '1' || target[1] > '7' ||
        target[2] != 'd' || target[3] < '1' || target[3] > '2')
        return "status=FAIL mount-flush-parse";
    if (policy.suppressed()) return "status=FAIL mount-flush-suppressed";
    switch (save(target[1] - '0', target[3] - '1')) {
    case FloppyWrite::UnknownDrive: return "status=FAIL mount-flush-no-drive";
    case FloppyWrite::Unsupported: return "status=FAIL mount-flush-unsupported";
    case FloppyWrite::Empty: return "status=FAIL mount-flush-no-media";
    case FloppyWrite::Protected: return "status=FAIL mount-flush-write-protected";
    case FloppyWrite::Unchanged: return "status=OK mount flush changed=0 output=none";
    case FloppyWrite::Image: return "status=OK mount flush changed=1 output=image";
    case FloppyWrite::Sidecar: return "status=OK mount flush changed=1 output=sidecar";
    case FloppyWrite::Failed: break;
    }
    return "status=FAIL mount-flush-write-failed";
}
}
