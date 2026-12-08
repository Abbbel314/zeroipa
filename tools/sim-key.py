#!/usr/bin/env python3
"""桌面模拟器按键注入工具（Windows 调试用）。

踩过的坑，别再试错：
  * `keybd_event` 和 `PostMessage` 对 SDL 窗口**都没用**（收不到或被过滤），
    只有 `SendMessage(WM_KEYDOWN/UP)` 能驱动它。
  * 窗口不在前台时 SDL 会忽略按键 —— 必须先 AttachThreadInput 抢前台（已内置）。
  * 字符键（4/5/6/7/8/9 等）额外要发 WM_CHAR，只发 KEYDOWN 不够。
  * 自动截图这条路走不通：PrintWindow 抓不到 SDL 的 D3D 表面（全黑），
    ImageGrab 在 125% 缩放显示器上又容易错位。要看效果就盯屏幕，或让程序自己打日志。

用法：
    python tools/sim-key.py 9              # 发一次 '9'
    python tools/sim-key.py f12            # 发一次 F12（fn+P）
    python tools/sim-key.py 9 9 9          # 连发

有效果就看屏幕，别指望自动截图：PrintWindow 抓不到 SDL 的 D3D 表面（全黑），
ImageGrab 在 125% 缩放显示器上又容易错位。要留证据就让程序自己打日志。

前提：模拟器已在跑（窗口标题 `ZeroiOSSideload Simulator`）。
"""
import ctypes
import sys
import time
from ctypes import wintypes

WINDOW_TITLE = "ZeroiOSSideload Simulator"
SCREEN_X, SCREEN_Y = 155, 21      # 屏幕在客户区里的偏移（desktop_simulator_frame.h 的 kScreenX/Y）
SCREEN_W, SCREEN_H = 320, 170

u = ctypes.windll.user32
g = ctypes.windll.gdi32

# 高 DPI 显示器上（常见 125% = DPI 120），unaware 进程拿到的 GetClientRect 是虚拟坐标，
# PrintWindow 抓出来却是物理像素 —— 裁剪全错位。先声明 per-monitor DPI aware。
try:
    ctypes.windll.shcore.SetProcessDpiAwareness(2)
except Exception:
    try:
        u.SetProcessDPIAware()
    except Exception:
        pass

VK = {
    "f1": 0x70, "f2": 0x71, "f3": 0x72, "f4": 0x73, "f5": 0x74, "f6": 0x75,
    "f7": 0x76, "f8": 0x77, "f9": 0x78, "f10": 0x79, "f11": 0x7A, "f12": 0x7B,
    "esc": 0x1B, "enter": 0x0D, "tab": 0x09, "space": 0x20,
    "left": 0x25, "up": 0x26, "right": 0x27, "down": 0x28,
    "del": 0x2E, "backspace": 0x08, "printscreen": 0x2C, "help": 0x2F,
}


def find_window():
    hwnd = u.FindWindowW(None, WINDOW_TITLE)
    if not hwnd:
        raise SystemExit("找不到窗口 %r —— 模拟器没在跑？" % WINDOW_TITLE)
    return hwnd


def force_foreground(hwnd):
    """把窗口抢到前台。

    Windows 有前台锁：普通 SetForegroundWindow 经常被拒，必须先用
    AttachThreadInput 挂到自己线程，再 SetForegroundWindow + SetFocus。
    """
    k32 = ctypes.windll.kernel32
    if u.GetForegroundWindow() == hwnd:
        return
    fg = u.GetForegroundWindow()
    tid_fg = u.GetWindowThreadProcessId(fg, None)
    tid_me = k32.GetCurrentThreadId()
    u.AttachThreadInput(tid_me, tid_fg, True)
    u.BringWindowToTop(hwnd)
    u.ShowWindow(hwnd, 9)
    u.SetForegroundWindow(hwnd)
    u.SetFocus(hwnd)
    u.AttachThreadInput(tid_me, tid_fg, False)
    time.sleep(0.35)


def press(hwnd, name):
    code = VK.get(name)
    if code is None:
        if len(name) == 1:
            code = ord(name.upper())
        else:
            raise SystemExit("不认识的键 %r" % name)
    # SDL 只在窗口持有键盘焦点时才处理 WM_KEYDOWN，先把它抬到前台
    force_foreground(hwnd)
    scan = u.MapVirtualKeyW(code, 0)
    down = 1 | (scan << 16)
    up = down | (1 << 30) | (1 << 31)
    u.SendMessageW(hwnd, 0x0100, code, down)     # WM_KEYDOWN
    # 字符键（4/5/6/7/8/9、字母）在本程序里走 SDL_TEXTINPUT → WM_CHAR，
    # 只发 WM_KEYDOWN 是不够的；F12 这类控制键则只需要 KEYDOWN/UP。
    if len(name) == 1 and name.isprintable():
        u.SendMessageW(hwnd, 0x0102, ord(name), 1)   # WM_CHAR
    time.sleep(0.05)
    u.SendMessageW(hwnd, 0x0101, code, up)       # WM_KEYUP


def main(argv):
    if not argv:
        print(__doc__)
        return 1

    hwnd = find_window()

    for name in argv:
        press(hwnd, name)
        time.sleep(0.35)
    print("已发送:", " ".join(argv))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
