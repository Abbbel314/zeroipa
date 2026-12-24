/*
 * ZeroIPA - backend bridge implementation
 *
 * SPDX-License-Identifier: MIT
 */

#include "backend_bridge.h"

#include <array>
#include <cstdio>
#include <sstream>
#include <string>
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
    result.ok = true;
    result.exit_code = 0;
    result.lines = mock_lines(args);
    return result;
#else
    const std::string command = std::string(kCliName) + " " + args + " --lines 2>&1";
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

} // namespace backend
