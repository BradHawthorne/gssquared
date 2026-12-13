// Resolve the fixed tap destinations together before any truncating open.
#pragma once
#include <filesystem>
#include <initializer_list>
#include <string>
#include <stdexcept>
#include <vector>
#ifdef _WIN32
#include <cwchar>
#endif

namespace a2tap_paths {
inline constexpr const char *session_files[] = {
    "zp_stream.ndjson", "text_pages.ndjson", "keypress_events.ndjson", "disk_writes.ndjson"
};

struct Output { const char *label, *path; };

inline bool same_name(const std::filesystem::path &a, const std::filesystem::path &b) {
#ifdef _WIN32
    // The CRT also ignores trailing dots and spaces on ordinary Windows paths.
    auto normal = [](const auto &p) {
        auto text = p.native();
        text.erase(text.find_last_not_of(L". ") + 1);
        return text;
    };
    return _wcsicmp(normal(a).c_str(), normal(b).c_str()) == 0;
#else
    return a == b;
#endif
}

// Empty means the paths are distinct. No file is opened or created here.
// The caller passes the effective names after resolving environment aliases.
inline std::string check(const char *tap, const char *dir, std::initializer_list<Output> extra) {
    namespace fs = std::filesystem;
    struct Target { std::string label; fs::path path; bool exists; };
    std::vector<Target> targets;
    try {
        auto add = [&](const char *label, const char *name) {
            if (!name) return;
            auto absolute = fs::absolute(name);
            const bool exists = fs::exists(absolute);
            if (!exists && fs::is_symlink(absolute))
                throw std::runtime_error(std::string(label) + " unresolved output link '" + name + "'");
            targets.push_back({std::string(label) + " '" + name + "'",
                               fs::weakly_canonical(absolute), exists});
        };
        if (dir) for (const char *leaf : session_files)
            add(leaf, (std::string(dir) + "/" + leaf).c_str());
        add("A2GSPU_TAP", tap);
        for (auto &item : extra) add(item.label, item.path);
        for (auto a = targets.begin(); a != targets.end(); ++a) {
            for (auto b = targets.begin(); b != a; ++b) {
                // Equivalent also detects hard links. For new files compare the
                // parent identities separately (e.g. a directory junction).
                if (same_name(a->path, b->path) ||
                    (a->exists && b->exists && fs::equivalent(a->path, b->path)) ||
                    (same_name(a->path.filename(), b->path.filename()) &&
                     fs::equivalent(a->path.parent_path(), b->path.parent_path())))
                    return "output collision between " + b->label + " and " + a->label;
            }
        }
    } catch (const std::exception &error) {
        return std::string("cannot validate outputs: ") + error.what();
    }
    return {};
}
}
