/*
 * ZeroIPA - backend bridge
 *
 * Runs the on-device CLI (zeroipactl) and hands its --lines output to
 * the UI. On the desktop simulator the binary is unavailable, so each command
 * returns a built-in mock so the pages still render.
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <string>
#include <vector>

namespace backend {

struct CommandResult {
    bool ok{false};
    int exit_code{-1};
    std::vector<std::string> lines;
};

/* Run `zeroipactl <args> --lines` and collect its output rows. */
CommandResult run_lines(const std::string& args);

/* Convenience wrappers used by the screens. */
CommandResult status();
CommandResult config();
CommandResult list_ipas();
CommandResult select_ipa(int index);
CommandResult sign();
CommandResult install();

/*
 * Asynchronous signing: `sign()` can block for tens of seconds (free-account
 * mode provisions an App ID/profile and installs over USB). The UI starts the
 * job and polls from the LVGL main thread; the worker only touches shared
 * state protected by a mutex.
 */
enum class SignAsyncState {
    Idle,
    Running,
    Finished,
};

/* Start signing on a background thread. Returns false when already running. */
bool sign_async_start();
bool sign_async_running();
/* Returns true once when a finished result is available (consumes it). */
bool sign_async_take_result(CommandResult& out);
/* Join the worker; call before process exit so the thread never outlives state. */
void sign_async_shutdown();

} // namespace backend
