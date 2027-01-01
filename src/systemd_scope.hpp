#pragma once
// Detach long-lived desktop wallpaper renderers into their own transient
// systemd user scope so tearing down a caller scope does not stop them.
#include <cerrno>
#include <chrono>
#include <cstdint>
#include <dlfcn.h>
#include <string>
#include <string_view>
#include <unistd.h>

namespace studio {
inline bool isDesktopRenderArgs(int argc, const char* const* argv) {
    if (argc < 2 || !argv || !argv[1]) return false;
    std::string_view role(argv[1]);
    if (role == "--awww-render") return true;
    if (role != "--render") return false;
    bool background = false, output = false, windowed = false;
    for (int i = 2; i < argc; ++i) {
        if (!argv[i]) continue;
        std::string_view arg(argv[i]);
        if (arg == "--window" || arg.starts_with("--window=")) windowed = true;
        else if (arg == "--screen-root" || arg.starts_with("--screen-root=") ||
                 arg == "--screen-span" || arg.starts_with("--screen-span="))
            output = true;
        else if (arg == "--layer=background" ||
                 (arg == "--layer" && i + 1 < argc && argv[i + 1] &&
                  std::string_view(argv[i + 1]) == "background"))
            background = true;
    }
    return background && output && !windowed;
}

inline std::string rendererScopeUnitName(pid_t pid, uint64_t nonce) {
    return "wallpaper-studio-renderer-" + std::to_string(pid) + "-" + std::to_string(nonce) + ".scope";
}

// Move the current process into a transient systemd user scope under app.slice.
// Uses libsystemd.so.0 via dlopen and falls back silently when unavailable.
inline bool detachToUserScope(std::string_view unitName = {},
                              std::chrono::milliseconds timeout = std::chrono::milliseconds(2000)) {
    struct sd_bus;
    struct sd_bus_message;
    struct sd_bus_slot;
    struct sd_bus_error;
    using Handler = int (*)(sd_bus_message*, void*, sd_bus_error*);
    using ReadFn = int (*)(sd_bus_message*, const char*, ...);

    struct JobWait {
        std::string unitName;
        std::string jobPath;
        std::string result;
        bool done = false;
        ReadFn read = nullptr;
    };

    auto onJobRemoved = [](sd_bus_message* m, void* userdata, sd_bus_error*) -> int {
        auto* wait = static_cast<JobWait*>(userdata);
        uint32_t id = 0;
        const char* job = nullptr;
        const char* unit = nullptr;
        const char* res = nullptr;
        if (wait->read(m, "uoss", &id, &job, &unit, &res) >= 0 && unit && wait->unitName == unit &&
            (wait->jobPath.empty() || (job && wait->jobPath == job))) {
            wait->result = res ? res : "";
            wait->done = true;
        }
        return 0;
    };

    void* lib = dlopen("libsystemd.so.0", RTLD_LAZY | RTLD_LOCAL);
    if (!lib) return false;

    auto sym = [&](const char* name) { return dlsym(lib, name); };
    auto openUser = reinterpret_cast<int (*)(sd_bus**)>(sym("sd_bus_open_user"));
    auto closeUnref = reinterpret_cast<sd_bus* (*)(sd_bus*)>(sym("sd_bus_flush_close_unref"));
    auto setTimeout = reinterpret_cast<int (*)(sd_bus*, uint64_t)>(sym("sd_bus_set_method_call_timeout"));
    auto addMatch = reinterpret_cast<int (*)(sd_bus*, sd_bus_slot**, const char*, Handler, void*)>(sym("sd_bus_add_match"));
    auto slotUnref = reinterpret_cast<sd_bus_slot* (*)(sd_bus_slot*)>(sym("sd_bus_slot_unref"));
    auto newCall = reinterpret_cast<int (*)(sd_bus*, sd_bus_message**, const char*, const char*, const char*, const char*)>(
        sym("sd_bus_message_new_method_call"));
    auto msgUnref = reinterpret_cast<sd_bus_message* (*)(sd_bus_message*)>(sym("sd_bus_message_unref"));
    auto append = reinterpret_cast<int (*)(sd_bus_message*, const char*, ...)>(sym("sd_bus_message_append"));
    auto openCont = reinterpret_cast<int (*)(sd_bus_message*, char, const char*)>(sym("sd_bus_message_open_container"));
    auto closeCont = reinterpret_cast<int (*)(sd_bus_message*)>(sym("sd_bus_message_close_container"));
    auto appendArr = reinterpret_cast<int (*)(sd_bus_message*, char, const void*, size_t)>(sym("sd_bus_message_append_array"));
    auto call = reinterpret_cast<int (*)(sd_bus*, sd_bus_message*, uint64_t, sd_bus_error*, sd_bus_message**)>(sym("sd_bus_call"));
    auto read = reinterpret_cast<ReadFn>(sym("sd_bus_message_read"));
    auto process = reinterpret_cast<int (*)(sd_bus*, sd_bus_message**)>(sym("sd_bus_process"));
    auto waitBus = reinterpret_cast<int (*)(sd_bus*, uint64_t)>(sym("sd_bus_wait"));

    if (!openUser || !closeUnref || !addMatch || !slotUnref || !newCall || !msgUnref ||
        !append || !openCont || !closeCont || !appendArr || !call || !read || !process || !waitBus) {
        dlclose(lib);
        return false;
    }

    const pid_t self = getpid();
    const auto nonce = static_cast<uint64_t>(std::chrono::steady_clock::now().time_since_epoch().count());
    const std::string unit = unitName.empty() ? rendererScopeUnitName(self, nonce) : std::string(unitName);
    const uint64_t timeoutUsec = timeout.count() > 0 ? static_cast<uint64_t>(timeout.count()) * 1000ULL : 1ULL;

    sd_bus* bus = nullptr;
    sd_bus_slot* slot = nullptr;
    sd_bus_message* subReq = nullptr;
    sd_bus_message* subReply = nullptr;
    sd_bus_message* req = nullptr;
    sd_bus_message* reply = nullptr;
    bool ok = false;

    if (openUser(&bus) >= 0 && bus) {
        if (setTimeout) setTimeout(bus, timeoutUsec);
        JobWait waiter{unit, {}, {}, false, read};
        int r = addMatch(
            bus, &slot,
            "type='signal',sender='org.freedesktop.systemd1',"
            "path='/org/freedesktop/systemd1',interface='org.freedesktop.systemd1.Manager',"
            "member='JobRemoved'",
            onJobRemoved, &waiter);
        // Subscribe guarantees JobRemoved is broadcast even when no other client listens.
        if (r >= 0) r = newCall(bus, &subReq, "org.freedesktop.systemd1", "/org/freedesktop/systemd1",
                                "org.freedesktop.systemd1.Manager", "Subscribe");
        if (r >= 0) r = call(bus, subReq, timeoutUsec, nullptr, &subReply);
        if (r >= 0) r = newCall(bus, &req, "org.freedesktop.systemd1", "/org/freedesktop/systemd1",
                                "org.freedesktop.systemd1.Manager", "StartTransientUnit");
        if (r >= 0) r = append(req, "ss", unit.c_str(), "fail");
        if (r >= 0) r = openCont(req, 'a', "(sv)");
        if (r >= 0) r = append(req, "(sv)", "Description", "s", "Wallpaper Studio renderer");
        if (r >= 0) r = append(req, "(sv)", "Slice", "s", "app.slice");
        if (r >= 0) r = append(req, "(sv)", "CollectMode", "s", "inactive-or-failed");
        if (r >= 0) {
            r = openCont(req, 'r', "sv");
            if (r >= 0) r = append(req, "s", "PartOf");
            if (r >= 0) r = openCont(req, 'v', "as");
            if (r >= 0) r = openCont(req, 'a', "s");
            if (r >= 0) r = append(req, "s", "graphical-session.target");
            if (r >= 0) r = closeCont(req);
            if (r >= 0) r = closeCont(req);
            if (r >= 0) r = closeCont(req);
        }
        if (r >= 0) {
            uint32_t pid = static_cast<uint32_t>(self);
            r = openCont(req, 'r', "sv");
            if (r >= 0) r = append(req, "s", "PIDs");
            if (r >= 0) r = openCont(req, 'v', "au");
            if (r >= 0) r = appendArr(req, 'u', &pid, sizeof(pid));
            if (r >= 0) r = closeCont(req);
            if (r >= 0) r = closeCont(req);
        }
        if (r >= 0) r = closeCont(req);
        if (r >= 0) r = openCont(req, 'a', "(sa(sv))");
        if (r >= 0) r = closeCont(req);
        if (r >= 0) r = call(bus, req, timeoutUsec, nullptr, &reply);
        if (r >= 0 && reply) {
            const char* job = nullptr;
            if (read(reply, "o", &job) >= 0 && job) {
                waiter.jobPath = job;
                auto deadline = std::chrono::steady_clock::now() + timeout;
                while (!waiter.done) {
                    int pr = process(bus, nullptr);
                    if (pr < 0) break;
                    if (pr > 0) continue;
                    auto now = std::chrono::steady_clock::now();
                    if (now >= deadline) break;
                    auto rem = std::chrono::duration_cast<std::chrono::microseconds>(deadline - now).count();
                    int wr = waitBus(bus, rem > 0 ? static_cast<uint64_t>(rem) : 0ULL);
                    if (wr < 0 && wr != -EINTR) break;
                }
                ok = waiter.done && waiter.result == "done";
            }
        }
    }

    if (reply) msgUnref(reply);
    if (req) msgUnref(req);
    if (subReply) msgUnref(subReply);
    if (subReq) msgUnref(subReq);
    if (slot) slotUnref(slot);
    if (bus) closeUnref(bus);
    dlclose(lib);
    return ok;
}
}
