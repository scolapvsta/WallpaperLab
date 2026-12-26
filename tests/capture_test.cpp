#include "catalog.hpp"

#include <chrono>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sys/wait.h>
#include <unistd.h>

using namespace lab;

static void require(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}

int main() {
    // The test uses private shell fixtures without contacting the desktop.
    const auto temp = fs::current_path()/("capture-test-"+std::to_string(getpid()));
    try {
        fs::create_directory(temp);
        const auto helper = temp/"hyprctl";
        std::ofstream(helper) << R"(#!/bin/sh
case "$1" in
    text) printf '%s' "$2" ;;
    fail) printf 'failure'; exit 2 ;;
    open) /usr/bin/sleep 1; printf 'opened' > "$2" ;;
    overflow) /usr/bin/head -c 4194305 /dev/zero ;;
    inherited) /usr/bin/sleep 60 & exit 0 ;;
    closed) exec 1>&-; exec /usr/bin/sleep 60 ;;
esac
)";
        fs::permissions(helper, fs::perms::owner_all);
        setenv("PATH", temp.c_str(), 1);
        require(capture({"missing-command"}).empty(),"spawn failure");
        require(capture({"hyprctl","text","a b $1"}) == std::vector<std::string>{"a b $1"},"argument changed");
        require(capture({"hyprctl","fail"}).empty(),"unexpected failure output");
        require(capture({"hyprctl","fail"},true) == std::vector<std::string>{"failure"},"missing failure output");
        require(capture({"hyprctl","overflow"},true).empty(),"oversized output accepted");
        for (auto mode : {"inherited","closed"}) {
            const auto start = std::chrono::steady_clock::now();
            require(capture({"hyprctl",mode},true).empty(),"timeout reported as success");
            require(std::chrono::steady_clock::now()-start < std::chrono::seconds(5),"timeout too slow");
        }
        fs::create_symlink(helper,temp/"xdg-open");
        const auto opened = std::chrono::steady_clock::now();
        require(!capture({"xdg-open","open",(temp/"opened").string()}).empty(),"launch failed");
        require(std::chrono::steady_clock::now()-opened < std::chrono::milliseconds(500),"launcher blocked");
        for(int i=0;i<60&&!fs::exists(temp/"opened");++i)usleep(50000);
        require(fs::exists(temp/"opened"),"external process did not complete");
        usleep(100000);
        int status = 0;
        require(waitpid(-1,&status,WNOHANG)==-1 && errno==ECHILD,"helper not reaped");
        fs::remove_all(temp);
        std::cout << "Bounded capture, argument fidelity, timeout and child cleanup passed\n";
    } catch (const std::exception& e) {
        fs::remove_all(temp);
        std::cerr << e.what() << '\n';
        return 1;
    }
}
