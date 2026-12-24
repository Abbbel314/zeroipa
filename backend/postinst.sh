#!/bin/sh
# ZeroIPA postinst — 给 zsign 加可执行位并生成用户配置目录。
set -e

APP_NAME="zeroipa"
BACKEND_DIR="/usr/share/${APP_NAME}/backend"

if [ -f "${BACKEND_DIR}/zsign/zsign-arm64" ]; then
    chmod +x "${BACKEND_DIR}/zsign/zsign-arm64" || true
fi
if [ -f "${BACKEND_DIR}/zeroipactl" ]; then
    chmod +x "${BACKEND_DIR}/zeroipactl" || true
fi
if [ -f "${BACKEND_DIR}/setup.sh" ]; then
    chmod +x "${BACKEND_DIR}/setup.sh" || true
fi

# 为实际登录用户准备配置目录（安装时通常是 root 或第一个普通用户）。
TARGET_USER="${SUDO_USER:-$(id -un)}"
TARGET_HOME="$(getent passwd "${TARGET_USER}" 2>/dev/null | cut -d: -f6 || true)"
if [ -n "${TARGET_HOME}" ] && [ -d "${TARGET_HOME}" ]; then
    mkdir -p "${TARGET_HOME}/.config/${APP_NAME}" || true
    # Default local IPA drop folder (~/ipa): create it on install.
    mkdir -p "${TARGET_HOME}/ipa" || true
    chown -R "${TARGET_USER}:${TARGET_USER}" "${TARGET_HOME}/.config/${APP_NAME}" "${TARGET_HOME}/ipa" 2>/dev/null || true
fi

# 允许 zeroipactl 自行拉起 usbmuxd（iPhone 热插拔时 udev 会自动起，这里兜底冷启动）。
if [ -d /etc/sudoers.d ] && [ -n "${TARGET_USER}" ] && id "${TARGET_USER}" >/dev/null 2>&1; then
    printf '%s ALL=(root) NOPASSWD: /usr/bin/systemctl start usbmuxd\n' "${TARGET_USER}" \
        > /etc/sudoers.d/${APP_NAME}-usbmuxd 2>/dev/null || true
    chmod 440 /etc/sudoers.d/${APP_NAME}-usbmuxd 2>/dev/null || true
fi

# systemd 环境下重载 unit，让续签 timer 可用（未启用，由用户决定）。
if command -v systemctl >/dev/null 2>&1; then
    systemctl daemon-reload >/dev/null 2>&1 || true
fi

echo "[${APP_NAME}] installed. Configure ~/.config/${APP_NAME}/sign.json then run:"
echo "  zeroipactl status"
echo "Optional auto-renewal: systemctl --user enable --now ${APP_NAME}-renew.timer"

exit 0
