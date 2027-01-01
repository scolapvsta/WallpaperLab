#include "systemd_scope.hpp"
#include <chrono>
#include <csignal>
#include <cstdlib>
#include <fcntl.h>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <spawn.h>
#include <sstream>
#include <stdexcept>
#include <string>
#include <sys/wait.h>
#include <thread>
#include <unistd.h>
#include <vector>

extern char** environ;
namespace fs = std::filesystem;

static void check(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}

static std::string readCgroup(pid_t pid) {
    std::ifstream file("/proc/" + std::to_string(pid) + "/cgroup");
    std::string line;
    std::getline(file, line);
    return line;
}

static std::string readStartTime(pid_t pid) {
    std::ifstream file("/proc/" + std::to_string(pid) + "/stat");
    std::string line;
    std::getline(file, line);
    auto pos = line.rfind(')');
    if (pos == std::string::npos) return {};
    std::istringstream stream(line.substr(pos + 2));
    std::string token;
    for (int i = 0; i <= 19; ++i) stream >> token;
    return token;
}

static int runProcess(const std::vector<std::string>& args, std::string* output = nullptr) {
    int pipes[2]{-1, -1};
    if (output && pipe(pipes) != 0) throw std::runtime_error("pipe failed");
    posix_spawn_file_actions_t fa;
    posix_spawn_file_actions_init(&fa);
    posix_spawn_file_actions_addopen(&fa, STDIN_FILENO, "/dev/null", O_RDONLY, 0);
    if (output) {
        posix_spawn_file_actions_addclose(&fa, pipes[0]);
        posix_spawn_file_actions_adddup2(&fa, pipes[1], STDOUT_FILENO);
        posix_spawn_file_actions_adddup2(&fa, pipes[1], STDERR_FILENO);
        posix_spawn_file_actions_addclose(&fa, pipes[1]);
    } else {
        posix_spawn_file_actions_addopen(&fa, STDOUT_FILENO, "/dev/null", O_WRONLY, 0);
        posix_spawn_file_actions_adddup2(&fa, STDOUT_FILENO, STDERR_FILENO);
    }
    std::vector<char*> av;
    for (const auto& s : args) av.push_back(const_cast<char*>(s.c_str()));
    av.push_back(nullptr);
    pid_t pid = -1;
    int err = posix_spawnp(&pid, av[0], &fa, nullptr, av.data(), environ);
    posix_spawn_file_actions_destroy(&fa);
    if (output) close(pipes[1]);
    if (err != 0) {
        if (output) close(pipes[0]);
        return -1;
    }
    if (output) {
        char buf[512];
        ssize_t n;
        while ((n = read(pipes[0], buf, sizeof(buf))) > 0) output->append(buf, static_cast<size_t>(n));
        close(pipes[0]);
    }
    int status = 0;
    while (waitpid(pid, &status, 0) < 0 && errno == EINTR) {}
    return WIFEXITED(status) ? WEXITSTATUS(status) : -1;
}

static void checkArgs() {
    const char* single[] = {"wallpaper-studio", "--render", "--ready-file", "/tmp/r", "--layer", "background", "--screen-root", "DP-1", "--bg", "/tmp/w"};
    const char* span[] = {"wallpaper-studio", "--render", "--layer=background", "--screen-span=DP-1,DP-3", "--bg", "/tmp/w"};
    const char* awww[] = {"wallpaper-studio", "--awww-render", "--ready-file", "/tmp/r", "[]"};
    const char* preview[] = {"wallpaper-studio", "--render", "--ready-file", "/tmp/r", "--window", "0x0x1100x620", "/tmp/w"};
    const char* conflict[] = {"wallpaper-studio", "--render", "--layer", "background", "--screen-root", "DP-1", "--window", "0x0x640x360", "/tmp/w"};
    const char* greeter[] = {"wallpaper-studio", "--render", "--layer", "overlay", "--screen-root", "DP-1", "--bg", "/tmp/w"};
    const char* direct[] = {"wallpaper-studio", "--render", "--screen-root", "DP-1", "--bg", "/tmp/w"};
    const char* cli[] = {"wallpaper-studio", "--restore"};

    check(studio::isDesktopRenderArgs(10, single), "single-output desktop --render must detach");
    check(studio::isDesktopRenderArgs(6, span), "span desktop --render must detach");
    check(studio::isDesktopRenderArgs(5, awww), "--awww-render must detach");
    check(!studio::isDesktopRenderArgs(7, preview), "windowed preview must not detach");
    check(!studio::isDesktopRenderArgs(9, conflict), "windowed override must not detach");
    check(!studio::isDesktopRenderArgs(7, greeter), "login overlay must not detach");
    check(!studio::isDesktopRenderArgs(6, direct), "direct test --render without background layer must not detach");
    check(!studio::isDesktopRenderArgs(2, cli), "controller CLI must not detach");
    check(!studio::isDesktopRenderArgs(1, cli), "no-arg invocation must not detach");

    auto a = studio::rendererScopeUnitName(1234, 5678);
    auto b = studio::rendererScopeUnitName(1234, 5679);
    check(a == "wallpaper-studio-renderer-1234-5678.scope", "unexpected scope unit name");
    check(a != b, "distinct nonces must produce distinct scope names");
}

static void checkFallbackChild(const char* selfExe, const char* busAddress) {
    int pipes[2]{-1, -1};
    check(pipe(pipes) == 0, "pipe failed");
    auto t0 = std::chrono::steady_clock::now();
    pid_t pid = fork();
    check(pid >= 0, "fork failed");
    if (pid == 0) {
        close(pipes[0]);
        dup2(pipes[1], STDOUT_FILENO);
        dup2(pipes[1], STDERR_FILENO);
        close(pipes[1]);
        if (busAddress) setenv("DBUS_SESSION_BUS_ADDRESS", busAddress, 1);
        else unsetenv("DBUS_SESSION_BUS_ADDRESS");
        setenv("XDG_RUNTIME_DIR", "/tmp/wallpaper-studio-missing-xdg-runtime", 1);
        execl(selfExe, selfExe, "--child-fallback", nullptr);
        _exit(127);
    }
    close(pipes[1]);
    std::string out;
    char buf[256];
    ssize_t n;
    while ((n = read(pipes[0], buf, sizeof(buf))) > 0) out.append(buf, static_cast<size_t>(n));
    close(pipes[0]);
    int status = 0;
    while (waitpid(pid, &status, 0) < 0 && errno == EINTR) {}
    auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0);
    check(WIFEXITED(status) && WEXITSTATUS(status) == 0, "fallback child must exit 0");
    check(out.empty(), "fallback must not emit stdout or stderr noise");
    check(elapsed.count() < 1500, "fallback must fail fast");
}

static bool hasUserSystemd() {
    if (access("/usr/bin/systemd-run", X_OK) != 0 || access("/usr/bin/systemctl", X_OK) != 0 ||
        access("/usr/bin/busctl", X_OK) != 0)
        return false;
    std::string out;
    return runProcess({"busctl", "--user", "get-property", "org.freedesktop.systemd1",
                       "/org/freedesktop/systemd1", "org.freedesktop.systemd1.Manager", "Version"},
                      &out) == 0;
}

static void checkLiveScopeSurvival(const char* selfExe) {
    auto root = fs::temp_directory_path() / ("wallpaper-studio-scope-test-" + std::to_string(getpid()));
    fs::create_directories(root);
    auto ready = root / "ready";
    const auto nonce = std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    const std::string callerUnit = "wallpaper-studio-test-caller-" + std::to_string(getpid()) + "-" + nonce + ".scope";
    const std::string childUnit = "wallpaper-studio-renderer-" + std::to_string(getpid()) + "-" + nonce + ".scope";
    const std::string failUnit = "wallpaper-studio-renderer-fail-" + std::to_string(getpid()) + "-" + nonce + ".scope";

    pid_t callerPid = -1;
    pid_t childPid = -1;
    try {
        std::vector<std::string> args = {
            "systemd-run", "--user", "--scope", "--quiet", "--collect",
            "--unit=" + callerUnit, "--",
            selfExe, "--caller", childUnit, ready.string()
        };
        std::vector<char*> av;
        for (auto& s : args) av.push_back(s.data());
        av.push_back(nullptr);
        int err = posix_spawnp(&callerPid, av[0], nullptr, nullptr, av.data(), environ);
        check(err == 0 && callerPid > 1, "failed to launch caller systemd scope");

        for (int i = 0; i < 200 && !fs::exists(ready); ++i)
            std::this_thread::sleep_for(std::chrono::milliseconds(20));
        check(fs::exists(ready), "detached child did not report readiness");

        std::string childStart, childCgroup;
        pid_t childPgid = -1;
        {
            std::ifstream f(ready);
            f >> childPid >> childPgid >> childStart;
            std::getline(f >> std::ws, childCgroup);
        }
        check(childPid > 1 && childPgid == childPid, "detached child must remain process group leader");
        check(childCgroup.ends_with("/app.slice/" + childUnit), "child cgroup did not move into app.slice scope");

        check(runProcess({"systemctl", "--user", "stop", callerUnit}) == 0, "failed to stop caller scope");
        int callerStatus = 0;
        while (waitpid(callerPid, &callerStatus, 0) < 0 && errno == EINTR) {}
        callerPid = -1;

        std::this_thread::sleep_for(std::chrono::milliseconds(150));
        check(kill(childPid, 0) == 0, "detached child died when caller scope stopped");
        check(getpgid(childPid) == childPid, "detached child lost process group leadership");
        check(readStartTime(childPid) == childStart, "detached child start time changed");
        check(readCgroup(childPid).ends_with("/app.slice/" + childUnit), "detached child cgroup changed");

        check(kill(-childPid, SIGTERM) == 0, "failed to stop detached child by process group");
        bool exited = false;
        for (int i = 0; i < 100; ++i) {
            if (kill(childPid, 0) != 0 && errno == ESRCH) {
                exited = true;
                break;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(20));
        }
        check(exited, "detached child did not exit after SIGTERM");
        childPid = -1;

        // Verify CollectMode=inactive-or-failed cleans up even a non-zero exit.
        check(runProcess({selfExe, "--child-fail", failUnit}) == 7, "failing detached child must preserve exit code");
        std::this_thread::sleep_for(std::chrono::milliseconds(150));
        std::string state;
        runProcess({"systemctl", "--user", "is-failed", failUnit}, &state);
        check(state.find("failed") != 0, "failed transient scope was not auto-collected");
    } catch (...) {
        if (childPid > 1) kill(-childPid, SIGKILL);
        if (callerPid > 1) {
            runProcess({"systemctl", "--user", "stop", callerUnit});
            int st = 0;
            waitpid(callerPid, &st, 0);
        }
        std::error_code ec;
        fs::remove_all(root, ec);
        throw;
    }
    std::error_code ec;
    fs::remove_all(root, ec);
}

int main(int argc, char** argv) {
    if (argc == 2 && std::string_view(argv[1]) == "--child-fallback") {
        return studio::detachToUserScope() ? 1 : 0;
    }
    if (argc == 3 && std::string_view(argv[1]) == "--child-fail") {
        if (!studio::detachToUserScope(argv[2])) return 2;
        return 7;
    }
    if (argc == 4 && std::string_view(argv[1]) == "--child-detach") {
        if (!studio::detachToUserScope(argv[2])) return 2;
        std::string tmp = std::string(argv[3]) + ".tmp";
        {
            std::ofstream out(tmp);
            out << getpid() << ' ' << getpgid(0) << ' ' << readStartTime(getpid()) << '\n' << readCgroup(getpid()) << '\n';
        }
        fs::rename(tmp, argv[3]);
        std::signal(SIGTERM, [](int) { _exit(0); });
        for (int i = 0; i < 300; ++i) std::this_thread::sleep_for(std::chrono::milliseconds(100));
        return 0;
    }
    if (argc == 4 && std::string_view(argv[1]) == "--caller") {
        posix_spawnattr_t attr;
        posix_spawnattr_init(&attr);
        posix_spawnattr_setflags(&attr, POSIX_SPAWN_SETSID);
        char* av[] = {argv[0], const_cast<char*>("--child-detach"), argv[2], argv[3], nullptr};
        pid_t child = -1;
        int err = posix_spawn(&child, argv[0], nullptr, &attr, av, environ);
        posix_spawnattr_destroy(&attr);
        if (err != 0) return 3;
        for (int i = 0; i < 300; ++i) std::this_thread::sleep_for(std::chrono::milliseconds(100));
        return 0;
    }

    checkArgs();
    checkFallbackChild(argv[0], nullptr);
    checkFallbackChild(argv[0], "unix:path=/tmp/wallpaper-studio-missing-dbus-socket");
    if (hasUserSystemd()) {
        checkLiveScopeSurvival(argv[0]);
        std::cout << "systemd scope: args, fallback, live scope survival and exit collection passed\n";
    } else {
        std::cout << "systemd scope: args and fallback passed (no user systemd manager in environment)\n";
    }
    return 0;
}
