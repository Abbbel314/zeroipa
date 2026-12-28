# ZeroIPA

中文 | [English](README.en.md)

把 CardputerZero 变成一台 iOS 侧载工作站：从 NAS 或本机选 IPA，用免费 Apple ID 签名，再通过 USB 装到 iPhone 上，全程不用开电脑。

## 功能

- **选 IPA**：从 NAS（SMB 共享）或本机 `~/ipa` 目录挑选 `.ipa` 文件
- **签名**：使用免费 Apple ID，经 EmLoad 完成签名；签名异步进行，Sign 页面有进度条提示
- **安装**：通过 USB 把签好的应用装到 iPhone
- **发布形式**：以 `.deb` 包经 APPLaunch 发布，在 CardputerZero 上安装使用

## 使用流程

1. 把 `.ipa` 文件放进 NAS 的 SMB 共享目录，或 CardputerZero 本机的 `~/ipa` 目录。
2. 在 ZeroIPA 里选择要安装的 IPA。
3. 用免费 Apple ID 登录并签名（EmLoad）。
4. 用 USB 线连接 iPhone，确认安装。
5. 如 iPhone 提示开发者未受信任，在「设置 → 通用 → VPN 与设备管理」里信任后即可打开应用。

## 配置

配置文件为 `config/zeroipa.conf`（设备上为 `/etc/zeroipa.conf`），目前只有一个可选项：

```ini
[application]
# dark_mode 不写 = 跟随机器主题（~/.config/cpz/theme.conf）
# 想让这个应用单独固定深浅，就取消下面一行的注释
#dark_mode=yes
```

`dark_mode` 可填 `yes` / `no`（也接受 `true` / `false`、`1` / `0`）。

## 注意事项

- 免费 Apple ID 签名有 Apple 的限制（证书有效期、可同时安装的应用数量等），到期后需要重新签名安装。
- 只安装你有权使用的 IPA 文件。
- Apple ID 凭据只用于签名，请勿把含凭据的本地文件提交到公开仓库。

## 构建

桌面模拟器（Linux 示例，macOS / Windows 见 CMakePresets.json 中的对应 preset）：

```shell
cmake --preset linux-x86-64
cmake --build --preset linux-x86-64-dbg
./build/linux-x86-64/Debug/zeroipa
```

CardputerZero 交叉编译并打包 `.deb`：

```shell
cmake --workflow --preset cp0-cross-package
```

生成的包在 `dist/` 下，拷到设备上用 `sudo apt install --no-install-recommends ./<包名>.deb` 安装。

## 许可证

MIT。第三方资源许可见 `assets/` 目录。
