#!/usr/bin/env python3
"""
ZeroIPA free-Apple-ID signer (runs inside the EmLoad virtualenv).

Called by zeroipactl when sign.json has "free_account": true:

    ~/.venvs/emload/bin/python zeroipa_emload_sign.py <ipa> [--signed-dir DIR] [--udid UDID]

EmLoad does the whole free-account flow for arbitrary IPAs:
  inspect IPA -> register device UDID -> issue 7-day development certificate ->
  create a team-scoped App ID -> download provisioning profile -> strip app
  extensions (free accounts cannot sign them) -> zsign -> install to the iPhone.

stdout: one JSON line {"ok": true, "result": {...}} or {"ok": false, "error": "..."}
stderr: EmLoad progress lines (kept for zeroipactl logs).

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import argparse
import json
import sys


def main() -> int:
    parser = argparse.ArgumentParser(prog="zeroipa_emload_sign")
    parser.add_argument("ipa")
    parser.add_argument("--signed-dir", default=None)
    parser.add_argument("--udid", default=None)
    parser.add_argument("--keep-extensions", action="store_true")
    args = parser.parse_args()

    try:
        from emload import sideload as ems
    except Exception as exc:  # noqa: BLE001
        print(json.dumps({"ok": False, "error": f"EmLoad 不可用：{exc}"}, ensure_ascii=False))
        return 1

    def progress(phase: str, _percent, message: str) -> None:
        print(f"[{phase}] {message}", file=sys.stderr, flush=True)

    try:
        result = ems.run_sideload(
            args.ipa,
            args.udid,
            keep_signed=True,
            signed_dir=args.signed_dir,
            remove_extensions=not args.keep_extensions,
            remove_uisd=True,
            on_progress=progress,
        )
    except Exception as exc:  # noqa: BLE001
        print(json.dumps({"ok": False, "error": str(exc)[:400]}, ensure_ascii=False))
        return 1

    for key in ("icon", "progress"):
        result.pop(key, None)
    print(json.dumps({"ok": True, "result": result}, ensure_ascii=False))
    return 0


if __name__ == "__main__":
    sys.exit(main())
