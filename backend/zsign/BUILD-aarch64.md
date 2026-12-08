# 自行编译 zsign aarch64

本机（Win10 1809）无 WSL2、无 aarch64 交叉编译器，**不要在本地尝试**。
以下两条路任选其一。

## 路线 A：直接用官方 Release（推荐，本次采用）

```bash
# 在有网络的机器上
curl -sL -o zsign-linux-aarch64.tar.gz \
  https://github.com/zhlynn/zsign/releases/download/v1.1.3/zsign-linux-aarch64.tar.gz
echo "cc6f82b351c2f2e136cb08119a50546d8fff797e7d9dda9c0c307ba059dff7e8  zsign-linux-aarch64.tar.gz" | sha256sum -c
tar -xzf zsign-linux-aarch64.tar.gz
file zsign   # ELF 64-bit LSB pie executable, ARM aarch64
```

国内下载可走 `https://gh-proxy.com/` 前缀。

## 路线 B：交叉编译（需要 x86_64 Linux / CI）

配方来自 zsign 上游 `.github/workflows/build.yml` 的 `build-linux` job：

```bash
sudo apt-get update
sudo apt-get install -y g++-aarch64-linux-gnu
sudo dpkg --add-architecture arm64
# 把 amd64 源锁定，另加 arm64 ports 源
sudo sed -i 's/^deb /deb [arch=amd64] /' /etc/apt/sources.list
echo "deb [arch=arm64] http://ports.ubuntu.com/ jammy main restricted universe" | sudo tee -a /etc/apt/sources.list
echo "deb [arch=arm64] http://ports.ubuntu.com/ jammy-updates main restricted universe" | sudo tee -a /etc/apt/sources.list
sudo apt-get update && sudo apt-get install -y libssl-dev:arm64

# 编译（zlib/minizip 用 vendored 源码）
mkdir -p bin
for f in src/third-party/zlib/*.c; do
  aarch64-linux-gnu-gcc -O3 -Wno-unused-result -I./src/third-party/zlib -c "$f" -o "$(basename "$f" .c).o"
done
aarch64-linux-gnu-gcc -O3 -I./src -I./src/third-party/zlib -c src/third-party/minizip/ioapi.c -o ioapi.o
aarch64-linux-gnu-gcc -O3 -I./src -I./src/third-party/zlib -c src/third-party/minizip/zip.c -o zip.o
aarch64-linux-gnu-gcc -O3 -I./src -I./src/third-party/zlib -c src/third-party/minizip/unzip.c -o unzip.o
aarch64-linux-gnu-g++ -std=c++11 -O3 -Wno-unused-result \
  -I./src -I./src/common -I./src/third-party/zlib \
  $(find src -name "*.cpp") *.o \
  -L/usr/lib/aarch64-linux-gnu -lssl -lcrypto \
  -o bin/zsign

file bin/zsign
```

注意：zsign 依赖 OpenSSL（`libssl-dev:arm64`）+ zip/unzip（已 vendored）。
设备端运行时需 `libssl3:arm64` / `libcrypto3:arm64`，Debian Trixie 上 apt 可装。
