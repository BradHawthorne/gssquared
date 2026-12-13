#pragma once
#include "../../src/a2gspu_tap_paths.hpp"
#include <chrono>
#include <fstream>
#include <iostream>
#include <stdexcept>

namespace tap_path_checks {
inline int run() {
    namespace fs = std::filesystem;
    const auto root = fs::canonical(fs::temp_directory_path()) /
        ("a2tap-paths-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    if (!fs::create_directory(root)) throw std::runtime_error("tap path fixture exists");
    struct Cleanup {
        fs::path root, previous;
        ~Cleanup() {
            std::error_code ec;
            fs::current_path(previous, ec);
            if (!ec && root.filename().string().rfind("a2tap-paths-", 0) == 0) fs::remove_all(root, ec);
        }
    } cleanup{root, fs::current_path()};
    fs::current_path(root);
    fs::create_directory("nested");
    int failures = 0;
    auto check = [&](bool ok, const char *label) {
        std::cout << (ok ? "PASS " : "FAIL ") << "tap paths " << label << '\n';
        if (!ok) ++failures;
    };
    auto collision = [](const char *file) {
        const auto error = a2tap_paths::check(nullptr, ".", {{"blocks", file}});
        return error.find("blocks") != std::string::npos && error.find("disk_writes.ndjson") != std::string::npos;
    };
    check(a2tap_paths::check(nullptr, nullptr, {}).empty(), "inactive");
    check(a2tap_paths::check("calls.log", ".", {{"blocks", "nested/disk_writes.ndjson"}}).empty(),
          "distinct files with equal basenames");
    check(collision("disk_writes.ndjson") && collision("nested/.././disk_writes.ndjson") &&
          collision((root/"disk_writes.ndjson").string().c_str()), "relative and absolute before creation");
#ifdef _WIN32
    check(collision("NESTED\\..\\DISK_WRITES.ndjson") && collision("disk_writes.ndjson. "),
          "Windows separators, case and trailing dots");
#endif
    check(!a2tap_paths::check("./text_pages.ndjson", ".", {}).empty(), "call log versus session");
    check(!a2tap_paths::check("calls.log", nullptr, {{"blocks", "./calls.log"}}).empty(),
          "call log versus explicit file");
    check(!a2tap_paths::check(nullptr, nullptr, {{"first", "a"}, {"second", "./a"}}).empty(),
          "two explicit files");
    check(fs::is_empty("nested") && !fs::exists("disk_writes.ndjson") && !fs::exists("calls.log"),
          "preflight created no outputs");
    std::ofstream("disk_writes.ndjson") << "preserved";
    std::ofstream("nested/disk_writes.ndjson") << "other";
    check(a2tap_paths::check(nullptr, ".", {{"blocks", "nested/disk_writes.ndjson"}}).empty(),
          "distinct existing files with equal basenames");
    fs::create_hard_link("disk_writes.ndjson", "other.log");
    check(collision("other.log"), "hard-link alias");
    fs::create_hard_link("disk_writes.ndjson", "keypress_events.ndjson");
    check(!a2tap_paths::check(nullptr, ".", {}).empty(), "aliased session outputs");
    fs::remove("keypress_events.ndjson");
    std::error_code ec;
    fs::create_symlink("disk_writes.ndjson", "linked.log", ec);
    if (!ec) {
        check(collision("linked.log"), "file symlink alias");
        fs::create_directory_symlink("nested", "other-dir");
        check(!a2tap_paths::check("other-dir/calls.log", nullptr, {{"blocks", "nested/calls.log"}}).empty(),
              "directory alias before creation");
        fs::create_symlink("text_pages.ndjson", "pending.log");
        check(!a2tap_paths::check("pending.log", ".", {}).empty(), "dangling link to a future output");
    } else {
        std::cout << "SKIP tap paths symlink creation: " << ec.message() << '\n';
    }
    std::string value;
    std::ifstream("disk_writes.ndjson") >> value;
    check(value == "preserved" && !fs::exists("zp_stream.ndjson"), "existing content untouched");
    return failures;
}
}
