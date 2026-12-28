# ZeroIPA

[中文](README.md) | English

Turn your CardputerZero into an iOS sideloading workstation: pick an IPA from your NAS or local storage, sign it with a free Apple ID, and install it on your iPhone over USB — no computer needed.

## Features

- **Pick an IPA**: choose `.ipa` files from a NAS (SMB share) or the local `~/ipa` directory
- **Sign**: sign with a free Apple ID via EmLoad; signing runs asynchronously with a progress bar on the Sign page
- **Install**: install the signed app on your iPhone over USB
- **Distribution**: shipped as a `.deb` package via APPLaunch for use on CardputerZero

## How it works

1. Put the `.ipa` file in your NAS SMB share, or in the `~/ipa` directory on the CardputerZero.
2. Select the IPA you want to install in ZeroIPA.
3. Sign in with a free Apple ID and sign the app (EmLoad).
4. Connect your iPhone with a USB cable and confirm the installation.
5. If iOS says the developer is untrusted, trust it under Settings → General → VPN & Device Management, then open the app.

## Configuration

The config file is `config/zeroipa.conf` (`/etc/zeroipa.conf` on the device). It currently has one option:

```ini
[application]
# Leave dark_mode unset to follow the device theme (~/.config/cpz/theme.conf)
# Uncomment the line below to fix this app to dark or light mode
#dark_mode=yes
```

`dark_mode` accepts `yes` / `no` (also `true` / `false`, `1` / `0`).

## Notes

- Free Apple ID signing is subject to Apple's limits (certificate validity, number of simultaneously installed apps, etc.); when it expires you will need to sign and install again.
- Only install IPA files you have the right to use.
- Your Apple ID credentials are only used for signing. Do not commit local files containing credentials to a public repository.

## Building

Desktop simulator (Linux example; see CMakePresets.json for macOS / Windows presets):

```shell
cmake --preset linux-x86-64
cmake --build --preset linux-x86-64-dbg
./build/linux-x86-64/Debug/zeroipa
```

Cross-compile for CardputerZero and package the `.deb`:

```shell
cmake --workflow --preset cp0-cross-package
```

The package is written to `dist/`. Copy it to the device and install with `sudo apt install --no-install-recommends ./<package>.deb`.

## License

MIT. See the `assets/` directory for third-party asset licenses.
