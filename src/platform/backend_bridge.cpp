/*
 * ZeroIPA - backend bridge implementation
 *
 * SPDX-License-Identifier: MIT
 */

#include "backend_bridge.h"

#include <array>
#include <chrono>
#include <cstdio>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#if !USE_DESKTOP
#include <sys/wait.h>
#endif

namespace backend {
namespace {

constexpr const char* kCliName = "zeroipactl";

#if USE_DESKTOP
/* Desktop simulator has no zsign/usbmuxd, so show representative mock rows. */
std::vector<std::string> mock_lines(const std::string& args) {
    if (args.rfind("status", 0) == 0) {
        return {
            "zsign        arm64 ready",
            "usbmuxd      off",
            "device       none",
            "last sign    --",
            "valid until  --",
        };
    }
    if (args.rfind("list", 0) == 0) {
        return {
            "dir  ~/ipa + NAS (4 ipa)",
            "1  Kumone.ipa",
            "2  [Nas] iTorrent.ipa",
            "3  [Nas] LiveContainer.ipa",
        };
    }
    if (args.rfind("select", 0) == 0) {
        return {"selected  Kumone.ipa", "press 5 to sign"};
    }
    if (args.rfind("config", 0) == 0) {
        return {
            "IPA          Kumone.ipa",
            "CERT         dev.p12",
            "PROV         dev.mobileprovision",
            "BUNDLE       com.kumone.ios",
            "METHOD       zsign (local)",
        };
    }
    if (args.rfind("sign", 0) == 0) {
        return {
            "signed       Kumone.ipa",
            "size         2048 KB",
            "valid until  2027-01-15",
            "stage        done",
        };
    }
    if (args.rfind("install", 0) == 0) {
        return {
            "installed    Kumone.ipa",
            "devices      1",
        };
    }
    return {"unknown command"};
}
#endif

} // namespace

CommandResult run_lines(const std::string& args) {
    CommandResult result;

#if USE_DESKTOP
    (void)kCliName;
    if (args.rfind("sign", 0) == 0) {
        // Mock signing takes ~1.8s so the indeterminate progress bar is visible
        // on the desktop simulator (desktop only; never slows the device).
        std::this_thread::sleep_for(std::chrono::milliseconds(1800));
    }
    result.ok = true;
    result.exit_code = 0;
    result.lines = mock_lines(args);
    return result;
#else
    const std::string command = std::string(kCliName) + " --lines " + args + " 2>&1";
    FILE* pipe = popen(command.c_str(), "r");
    if (!pipe) {
        std::fprintf(stderr, "[backend] popen failed: %s\n", command.c_str());
        result.lines = {"backend unavailable"};
        return result;
    }

    std::array<char, 512> buffer{};
    std::stringstream captured;
    while (fgets(buffer.data(), static_cast<int>(buffer.size()), pipe) != nullptr) {
        captured << buffer.data();
    }
    const int status = pclose(pipe);
    result.exit_code = (status == -1) ? -1 : WEXITSTATUS(status);
    result.ok = (result.exit_code == 0);

    std::istringstream stream(captured.str());
    std::string line;
    while (std::getline(stream, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (!line.empty()) {
            result.lines.push_back(line);
        }
    }
    if (!result.ok && result.lines.empty()) {
        result.lines.push_back("command failed");
    }
    return result;
#endif
}

CommandResult status()  { return run_lines("status"); }
CommandResult config()  { return run_lines("config"); }
CommandResult list_ipas() { return run_lines("list"); }
CommandResult select_ipa(int index) {
    return run_lines("select " + std::to_string(index));
}
CommandResult sign()    { return run_lines("sign"); }
CommandResult install() { return run_lines("install"); }

namespace {

std::mutex g_sign_mutex;
SignAsyncState g_sign_state = SignAsyncState::Idle;
CommandResult g_sign_result;
std::thread g_sign_worker;

} // namespace

bool sign_async_start() {
    std::thread finished_worker;
    {
        std::lock_guard<std::mutex> lock(g_sign_mutex);
        if (g_sign_state == SignAsyncState::Running) {
            return false;
        }
        if (g_sign_worker.joinable()) {
            finished_worker = std::move(g_sign_worker);
        }
        g_sign_result = CommandResult{};
        g_sign_state = SignAsyncState::Running;
        g_sign_worker = std::thread([] {
            CommandResult result = sign();
            std::lock_guard<std::mutex> lk(g_sign_mutex);
            g_sign_result = std::move(result);
            g_sign_state = SignAsyncState::Finished;
        });
    }
    if (finished_worker.joinable()) {
        finished_worker.join();
    }
    return true;
}

bool sign_async_running() {
    std::lock_guard<std::mutex> lock(g_sign_mutex);
    return g_sign_state == SignAsyncState::Running;
}

bool sign_async_take_result(CommandResult& out) {
    std::thread finished_worker;
    {
        std::lock_guard<std::mutex> lock(g_sign_mutex);
        if (g_sign_state != SignAsyncState::Finished) {
            return false;
        }
        out = g_sign_result;
        g_sign_result = CommandResult{};
        g_sign_state = SignAsyncState::Idle;
        if (g_sign_worker.joinable()) {
            finished_worker = std::move(g_sign_worker);
        }
    }
    if (finished_worker.joinable()) {
        finished_worker.join();
    }
    return true;
}

void sign_async_shutdown() {
    std::thread worker;
    {
        std::lock_guard<std::mutex> lock(g_sign_mutex);
        if (g_sign_worker.joinable()) {
            worker = std::move(g_sign_worker);
        }
    }
    if (worker.joinable()) {
        worker.join();
    }
}

} // namespace backend
