#pragma once
#include "preferences.hpp"
#include <chrono>
#include <fstream>
#include <stdexcept>
#include <unistd.h>

namespace lab {
inline fs::path startupFile() {
    return configDir().parent_path()/"autostart/wallpaper-lab.desktop";
}

inline std::string startupEntry() {
    const char* home = getenv("HOME");
    if (!home || !fs::path(home).is_absolute()) throw std::runtime_error("Invalid home directory");
    const auto launcher = (fs::path(home)/".local/bin/wallpaper-lab").string();
    // Desktop Entry Exec escaping is separate from shell escaping. There is
    // no shell here and no project path, preference or token in the entry.
    std::string quoted, plain;
    for (unsigned char c : launcher) {
        if (c < 32) throw std::runtime_error("Unsupported launcher path");
        if (c == '\\') plain += '\\';
        plain += c;
        if (c == '%') quoted += '%';
        if (c == '"' || c == '$' || c == '`' || c == '\\') quoted += "\\\\";
        if (c == '\\') quoted += '\\';
        quoted += c;
    }
    return "[Desktop Entry]\nType=Application\nName=Wallpaper Lab\n"
           "Comment=Restore saved wallpapers without opening the library\n"
           "Terminal=false\nStartupNotify=false\n"
           "TryExec=" + plain + "\nX-Wallpaper-Lab-Managed=true\nExec=\"" + quoted + "\" --session-start\n";
}

inline bool startupEnabled() {
    try {
        const auto file = startupFile();
        if (!fs::is_regular_file(fs::symlink_status(file))) return false;
        const auto expected = startupEntry();
        if (fs::file_size(file) != expected.size()) return false;
        std::ifstream input(file);
        return std::string(std::istreambuf_iterator<char>(input), {}) == expected;
    } catch (const std::exception&) { return false; }
}

inline void setStartup(bool enable) {
    ControllerLock lock;
    auto file = startupFile();
    const auto present = fs::exists(fs::symlink_status(file));
    if (present && !startupEnabled())
        throw std::runtime_error("An unrelated or edited autostart entry already exists");
    if (present == enable) return;
    if (!enable) {
        // Preserve the existing configuration before removing only our entry.
        const auto backup = stateDir()/"backups"/("autostart-" +
            std::to_string(std::chrono::system_clock::now().time_since_epoch().count()));
        fs::create_directories(backup);
        fs::copy_file(file, backup/file.filename());
        fs::remove(file);
        return;
    }
    auto content = startupEntry();
    auto launcher = fs::path(getenv("HOME"))/".local/bin/wallpaper-lab";
    if (!fs::is_regular_file(launcher) || access(launcher.c_str(), X_OK))
        throw std::runtime_error("Install the Wallpaper Lab launcher before enabling autostart");
    fs::create_directories(file.parent_path());
    auto temp = file.string() + ".XXXXXX";
    int fd = mkstemp(temp.data());
    if (fd < 0) throw std::runtime_error("Cannot create autostart entry");
    const auto bytes = write(fd, content.data(), content.size());
    const bool complete = close(fd) == 0 && bytes == static_cast<ssize_t>(content.size());
    // Link without replacement to avoid overwriting a concurrent user edit.
    const bool published = complete && link(temp.c_str(), file.c_str()) == 0;
    unlink(temp.c_str());
    if (!published) throw std::runtime_error("Cannot publish autostart entry");
}
}
