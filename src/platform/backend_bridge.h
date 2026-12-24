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

} // namespace backend
