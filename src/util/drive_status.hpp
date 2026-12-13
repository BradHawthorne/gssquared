#pragma once

#include <string>

// Outcome of an explicit save while the disk stays mounted.
enum class FloppyWrite { UnknownDrive, Unsupported, Empty, Protected, Unchanged, Image, Sidecar, Failed };

struct drive_status_t {
    bool is_mounted;
    std::string filename;  // Own the string data to avoid dangling pointers
    bool motor_on;
    int position;
    bool is_modified;
    bool is_write_protected;
};

