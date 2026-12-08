#!/usr/bin/env bash
# ZeroiOSSideload 安装后置脚本（deb postinst 与手工安装共用）
#
# 作用：
#   1. 给随包的 zsign-arm64 加可执行位
#   2. 装 CLI 到 /usr/bin
#   3. 建立 ~/.config/zeroiossideload 目录
#   4. 打印首次配置指引
#
# SPDX-License-Identifier: MIT
set -euo pipefail

APP_NAME="zeroiossideload"
BACKEND_DIR="${ZEROIOS_BACKEND_DIR:-/usr/share/${APP_NAME}/backend}"
ZSIGN="${BACKEND_DIR}/zsign/zsign-arm64"
CLI_SRC="${BACKEND_DIR}/zeroiossideloadctl"
CLI_DST="/usr/bin/zeroiossideloadctl"
CONFIG_DIR="${HOME}/.config/${APP_NAME}"

info() { printf '[%s] %s\n' "${APP_NAME}" "$*"; }
warn() { printf '[%s] WARN: %s\n' "${APP_NAME}" "$*" >&2; }

if [[ -f "${ZSIGN}" ]]; then
    chmod +x "${ZSIGN}" || warn "cannot chmod ${ZSIGN}"
    info "zsign ready: ${ZSIGN}"
else
    warn "zsign binary not found at ${ZSIGN}"
fi

if [[ -f "${CLI_SRC}" ]]; then
    install -m 0755 "${CLI_SRC}" "${CLI_DST}" 2>/dev/null || {
        # 非 root 时退回用户目录
        mkdir -p "${HOME}/.local/bin"
        install -m 0755 "${CLI_SRC}" "${HOME}/.local/bin/zeroiossideloadctl"
        info "installed CLI to ${HOME}/.local/bin (not root); add it to PATH"
    }
fi

mkdir -p "${CONFIG_DIR}"

if [[ ! -f "${CONFIG_DIR}/sign.json" ]]; then
    cat > "${CONFIG_DIR}/sign.json.example" <<'JSON'
{
  "ipa": "/home/user/ipa/App.ipa",
  "cert": "/home/user/certs/dev.p12",
  "cert_password": "CHANGE_ME",
  "provision": "/home/user/certs/dev.mobileprovision",
  "bundle_id": "",
  "output_dir": "/home/user/ipa/signed"
}
JSON
    info "wrote ${CONFIG_DIR}/sign.json.example — copy it to sign.json and fill in your paths"
fi

command -v ideviceinstaller >/dev/null 2>&1 || \
    warn "ideviceinstaller missing; run: sudo apt install ideviceinstaller usbmuxd"
command -v zsign >/dev/null 2>&1 || true

info "done. first run:"
info "  1) cp ${CONFIG_DIR}/sign.json.example ${CONFIG_DIR}/sign.json"
info "  2) edit sign.json (ipa / cert / cert_password / provision)"
info "  3) zeroiossideloadctl status"
