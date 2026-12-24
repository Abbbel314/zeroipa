# ZeroIPA（CardputerZero）— 工程说明

把 CPZ 当**随身 iOS 签名 / 侧载工作站**：在设备上用 zsign 给 IPA 重签名，通过
libimobiledevice 经 USB 装到 iPhone，并用一个定时器自动续签免费 Apple ID 的 7 天证书。

> 状态：**UI + 后端接线完成**。桌面模拟器走内置 mock 数据；真机调用
> `zeroipactl` 执行真实签名/装机。缺的是真机 + 你的 p12 才能端到端验证。

## 页面与键位

| 键 | 页面 | 内容 |
|---|---|---|
| `4` | IPA list | 扫描 `~/ipa/*.ipa`（真机），列出文件名 |
| `5` | Sign config | 读 `~/.config/zeroipa/sign.json`，显示 IPA/CERT/PROV/BUNDLE/METHOD |
| `6` | Status | zsign / usbmuxd / device / last sign / valid until |
| `7` | Help | 5 步侧载教程，再按 7 切换中/英 |
| `DEL` | 返回主页 | 不按 Fn 的 DEL（实为 BACKSPACE）也生效 |
| `ENTER` | 执行签名 | 仅在 Sign 页生效 |
| `ESC` 长按 | 退出 | 主页长按 |

## 后端组成

```
backend/
  zeroipactl        # Python CLI：sign / install / status / config / list / renew
  zsign/zsign-arm64         # 官方交叉编译 aarch64 二进制 v1.1.3（546KB）
  setup.sh                  # 安装后置：chmod zsign、装 CLI、建配置目录
  postinst.sh               # deb postinst 钩子（同上 + systemd daemon-reload）
  zeroipa-renew.service / .timer   # 每 6 天自动重签
```

### CLI 用法

```bash
zeroipactl status          # JSON
zeroipactl --lines status  # 定宽文本行（UI 用这个）
zeroipactl config          # 当前签名配置
zeroipactl list            # 列出 ~/ipa 下的 .ipa
zeroipactl sign            # 调 zsign 重签
zeroipactl install         # ideviceinstaller 装机
zeroipactl renew           # 定时任务：先签再装（无设备则只签）
```

### 配置文件 `~/.config/zeroipa/sign.json`

```json
{
  "ipa": "/home/user/ipa/App.ipa",
  "cert": "/home/user/certs/dev.p12",
  "cert_password": "CHANGE_ME",
  "provision": "/home/user/certs/dev.mobileprovision",
  "bundle_id": "",
  "output_dir": "/home/user/ipa/signed"
}
```

`bundle_id` 留空则沿用 IPA 原有的；填了会传 `zsign -b`。

## UI ↔ 后端桥

`src/platform/backend_bridge.{h,cpp}`：

- 真机（`!USE_DESKTOP`）：`popen("zeroipactl <cmd> --lines")`，逐行读定宽文本
- 桌面（`USE_DESKTOP`）：返回内置 mock 行，保证模拟器能看排版

这样 C++ 侧不用带 JSON 解析器，CLI 加 `--lines` 就输出对齐好的文本行。新增命令只需在
`_render_lines()` 里加分支 + bridge 里加个 mock。

## zsign arm64 怎么来的

本机是 Win10 1809，**装不了 WSL2**、也没有 aarch64 交叉编译器，所以没在本机手编。
zsign 上游自带交叉编译 CI，Release 直接产出 `zsign-linux-aarch64.tar.gz`：

- SHA256：`cc6f82b351c2f2e136cb08119a50546d8fff797e7d9dda9c0c307ba059dff7e8`
- `file`：`ELF 64-bit LSB pie executable, ARM aarch64`

自编配方见 `backend/zsign/BUILD-aarch64.md`。

## 编译

**本机模拟器**（已通过）：

```bat
build-sim-local.bat
:: 产物 build/mingw64/Debug/zeroipa.exe
:: 注意：重编译后若启动报缺 DLL，把 tools/deps/bin/*.dll 与 libstdc++ 等拷进 exe 同目录
```

**设备 arm64 + deb 打包**：走 GitHub Actions（本机缺 aarch64 工具链 / dpkg-deb / SDK sysroot）。

- 仓库：<https://github.com/Abbbel314/zeroipa>（public，分支 `main`）
- workflow：`.github/workflows/build-deb.yml` → push 到 `main` / 打 `v*` tag / 手动 dispatch 触发
- 产物：Actions run 页面的 artifact `zeroipa-deb`（arm64 `.deb`，约 2.1 MB）
- 依赖从哪来：`cmake/toolchains/cp0-aarch64-linux-gnu.cmake` 会自己下载
  `sdk_bsp.tar.gz` 当 sysroot，**不要**往 CI 里塞宿主 `libpng-dev` 之类（
  `CMAKE_FIND_ROOT_PATH_MODE_*` 是 `ONLY`，宿主库根本找不到）
- preset 要求 **CMake ≥ 3.31**（`CMakePresets.json` 的 `version: 6`），workflow 里已用
  `actions-setup-cmake` 钉到 `3.31.x`

## 已知限制

- 免费 Apple ID：7 天有效期、最多 3 个 App；TrollStore 仅 iOS 14.0–16.6.1 / 17.0
- 国行 iPhone 无官方第三方商店入口，但**个人 Apple ID 自签与地区无关**，可用
- CPZ 512MB 内存：小 IPA 没问题，几百 MB 大包签名会吃力
- 签名涉及 Apple ID / 证书凭据，上架商店需在描述里提示合规风险
- USB-SW 必须拨到 **Host** 档，否则 USB-A / 网口都不可用
