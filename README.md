<h1 align="center">Pi Roam for Linux</h1>

<p align="center">
  A native <strong>GTK4</strong> window for Pi Roam, built with <strong>WebKitGTK</strong>.<br>
  No Electron, no browser tab, and no system-wide Node.js installation.
</p>

<p align="center">
  <a href="https://github.com/omd0/pi-roam-linux/releases/latest"><strong>Download</strong></a> ·
  <a href="#install">Install</a> ·
  <a href="#using-the-app">Using the app</a> ·
  <a href="#build-from-source">Build from source</a> ·
  <a href="#how-it-works">How it works</a> ·
  <a href="#credits-and-disclaimer">Credits &amp; disclaimer</a>
</p>

> [!IMPORTANT]
> **Unofficial community build.** This project is independent of [Pi by Earendil](https://github.com/earendil-works/pi). The release packages include the Pi Roam runtime. You only need a DMG if you want to rebuild them yourself.

![Pi Roam on Linux in dark mode, with GTK navigation, the full onboarding grid, and the Connected panel](Pi-Roam-GTK-Connected.png)

*The GTK build at 125% text size, using a local test provider. The Home screen fits the window while longer lists scroll independently.*

## Install

**Pi Roam 1.12.0 · Linux revision 5 · x86-64**

Choose **one** package. All four use system GTK 4.10+, WebKitGTK 2.52+ (API `6.0`), and glibc 2.34+. You do not need a Mac or a global Node.js installation.

| Distribution | Download | Size |
| --- | --- | ---: |
| Ubuntu / Debian | [DEB](https://github.com/omd0/pi-roam-linux/releases/download/v1.12.0-linux.5/pi-roam_1.12.0%2B202612251826-5_amd64.deb) | 76 MiB |
| Fedora | [RPM](https://github.com/omd0/pi-roam-linux/releases/download/v1.12.0-linux.5/pi-roam-1.12.0%2B202612251826-5.x86_64.rpm) | 101 MiB |
| Arch Linux | [pacman package](https://github.com/omd0/pi-roam-linux/releases/download/v1.12.0-linux.5/pi-roam-1.12.0%2B202612251826-5-x86_64.pkg.tar.zst) | 109 MiB |
| Other compatible Linux desktops | [AppImage](https://github.com/omd0/pi-roam-linux/releases/download/v1.12.0-linux.5/Pi-Roam-1.12.0%2B202612251826-5-x86_64.AppImage) | 110 MiB |

These are unsigned community builds. Download [SHA256SUMS](https://github.com/omd0/pi-roam-linux/releases/download/v1.12.0-linux.5/SHA256SUMS) into the same directory as your package and run `sha256sum -c --ignore-missing SHA256SUMS`. Check that **your package** reports `OK` before installing. Checksums detect damaged downloads; they aren't a publisher signature.

**Upgrading?** Finish active work and select **Stop Server and Quit** in the app menu. Closing the window only hides it.

### Ubuntu / Debian

```bash
sudo apt install ./pi-roam_1.12.0+202612251826-5_amd64.deb
```

### Fedora

```bash
sudo dnf install ./pi-roam-1.12.0+202612251826-5.x86_64.rpm
```

### Arch Linux

```bash
sudo pacman -U ./pi-roam-1.12.0+202612251826-5-x86_64.pkg.tar.zst
```

After a package-manager install, select **Pi Roam** in your applications menu or run `pi-roam --open`.

### AppImage

```bash
chmod +x ./Pi-Roam-1.12.0+202612251826-5-x86_64.AppImage
./Pi-Roam-1.12.0+202612251826-5-x86_64.AppImage
```

No root access is needed to launch it. **This AppImage is not fully self-contained.** Install the GTK and WebKitGTK libraries above, plus `libatomic`, through your distribution. If FUSE is unavailable, append `--appimage-extract-and-run` to the launch command. Use the AppImage filename instead of `pi-roam` for CLI commands.

On first use the AppImage verifies and caches its application files under `${XDG_CACHE_HOME:-$HOME/.cache}/pi-roam/appimage/`. Allow about 500 MiB per build. This lets background workers continue after the mount goes away. Stop the server before cleaning the cache.

## What you get

- A dedicated desktop window with Back, Forward, Home, and a native application menu.
- Automatic local sign-in and a separate WebKit session for each Pi profile.
- Optional tray integration, the original `pi-roam` CLI, and a launcher with the DEB, RPM and Arch packages.

## Build from source

Skip this section if you downloaded a release.

| Component | Supported configuration |
| --- | --- |
| Build host | Linux x86-64 (`amd64`) |
| Desktop libraries | GTK ≥ 4.10 and WebKitGTK ≥ 2.52 (API `6.0`) |
| Pi Roam | **1.12.0** · build **202612251826** |
| Input | `Pi-Roam-202612251826.dmg` |
| Output | `dist/` by default; set `OUT_DIR` to change it |
| Tested on | Ubuntu 26.04.1 amd64 · GTK 4.22.4 · WebKitGTK 2.52.6 |

Obtain the original macOS disk image from a source you trust and are authorized to use. **You don't need a Mac.** The build checks the exact file, not just its name. Renaming a different release won't work.

<details>
<summary>Expected DMG checksum and offline build inputs</summary>

SHA-256 of `Pi-Roam-202612251826.dmg`:

```text
bcc2e521681e734f4c99288e4ab2f7146f2901696ccc3411885538df3d10d1c2
```

To build offline, put the following files in `archives/` alongside the `packaging/` directory:

- [`node-v26.15.1-linux-x64.tar.xz`](https://nodejs.org/dist/v26.15.1/node-v26.15.1-linux-x64.tar.xz)
- [`linux-x64-0.28.2.tgz`](https://registry.npmjs.org/@esbuild/linux-x64/-/linux-x64-0.28.2.tgz)
- AppImage only: [`runtime-x86_64`](https://github.com/AppImage/type2-runtime/releases/tag/continuous) from `fedfad5`, SHA-256 `617aa77314d57c8b8e4fae9c3f0b35af7b30d5529cb69e98f64f92510ed98a46`.

Run `ARCHIVES="$PWD/archives" bash packaging/build.sh all`. Missing files are downloaded. The [build script](packaging/build.sh) verifies the hashes in either case. If the rolling AppImage runtime changes, the build will reject it until a new digest has been reviewed.

</details>

### 1. Install build tools

On Ubuntu 26.04:

```bash
sudo apt update
sudo apt install git build-essential pkg-config libgtk-4-dev libwebkitgtk-6.0-dev \
  7zip curl ca-certificates xz-utils python3-pil desktop-file-utils dpkg-dev squashfs-tools
```

Check the library versions before building. Older WebKitGTK releases may lack the Navigation API required by the Pi Roam interface.

```bash
pkg-config --modversion gtk4 webkitgtk-6.0
```

RPM and Arch builds also require [nFPM](https://nfpm.goreleaser.com/) on `PATH` (tested with 2.43.0). For AppImage builds, install the [GitHub CLI](https://cli.github.com/) and authenticate it, or supply the pinned runtime offline.

### 2. Build as your normal user

```bash
git clone https://github.com/omd0/pi-roam-linux.git
cd pi-roam-linux
```

Place `Pi-Roam-202612251826.dmg` in this directory, next to `README.md`. Then run:

```bash
bash packaging/build.sh all
cd dist
sha256sum -c SHA256SUMS
```

The script checks the DMG and its runtime manifest, compiles the GTK host, then packages the same application files four ways. For just one output, replace `all` with `deb` (default), `rpm`, `archlinux`, or `appimage`. The `all` target also creates `SHA256SUMS`. **Don't run the build as root.**

### 3. Run the tests

```bash
cc -std=c17 -Wall -Wextra -Werror tests/address.c packaging/gtk/address.c -o /tmp/address-test $(pkg-config --cflags --libs glib-2.0)
/tmp/address-test
```

## Using the app

| To… | Use… |
| --- | --- |
| Open or restore the window | `pi-roam --open` |
| Try a separate profile | `pi-roam --open --pi demo` |
| Open a Pi on another machine | `pi-roam --open --url https://192.168.1.20:8443` |
| Navigate back, forward, or home | `Alt` + `←`, `Alt` + `→`, `Alt` + `Home` |
| Hide the window without stopping work | Close button or **Hide Window** |
| Quit the desktop but keep the server running | **Quit Desktop** or `pi-roam --open --quit` |
| Stop both the server and the desktop | **Stop Server and Quit** |
| Check the running Pi or find its files | `pi-roam status` · `pi-roam paths` |

For a named profile, pass the same `--pi` name to the other commands. Existing server profiles are reused. WebKit stores its own sign-in data under `pi-roam-gtk` in your XDG data and cache directories, separate from your browser.

> [!TIP]
> If the window can't connect, run `pi-roam status` and `pi-roam paths` to locate the server log. After fixing the problem, choose **Reconnect**. Launch the same package again to restore a hidden window.

### A Pi on another machine

`--url` opens a Pi Roam server that already runs elsewhere, such as on a home server. The app never starts or stops it. Only `https://` addresses are accepted, and the server must allow that address (`pi-roam server --host 0.0.0.0 --public-host 192.168.1.20:8443`, behind a proxy that provides HTTPS).

- **Certificate:** one your system trusts needs nothing. For one the server made itself, the app shows its SHA-256 fingerprint and asks once. Compare it with the server's (`openssl x509 -in server.crt -noout -fingerprint -sha256`). If the certificate changes later, the app warns and asks again. An expired certificate, or one for another address, is refused.
- **Sign-in:** run `pi-roam login --link` on the server and paste the link into the window. If the link names `127.0.0.1`, replace that address with the server's. The sign-in is kept for next time.

## How it works

The macOS distribution contains a native Mac window and a portable Pi Roam runtime. This project **replaces the window, not the Pi Roam application**. It doesn't run the macOS executable on Linux.

| Layer | What runs on Linux |
| --- | --- |
| [Desktop](packaging/gtk/main.c) | GTK4 provides the window, navigation buttons, menus, and single-instance behavior. |
| [Web view](packaging/gtk/bridge.c) | WebKitGTK renders Pi Roam's interface and speaks its [desktop bridge protocol](https://github.com/earendil-works/pi/blob/145f6b3a1f9239e82e587ad60a17290227ae1b55/apps/roam/plugins/host-bridge/spec/README.md). |
| [Local connection](packaging/gtk/server.c) | The host starts or reuses the local server and requests a one-time owner link for sign-in on `127.0.0.1`. |
| [Remote connection](packaging/gtk/remote.c) | With `--url`, the host checks the server's certificate before loading the page and takes a sign-in link from you. |
| [Packaging](packaging/build.sh) | The build takes the server, web interface, plugins, and icon from your DMG and supplies Linux builds of Node.js and esbuild. |

**Limits:** This is not a port of the Mac executable, Keychain, Sparkle updater, or Finder drag integration. External links and provider sign-ins may use your browser. Tray support depends on the desktop environment.

**Verification:** The four revision 5 packages contain the same 35,150 application files. APT, RPM and pacman read the respective packages. The extracted DEB, RPM and Arch builds and the executable AppImage were launched on Ubuntu 26.04.1 in separate Xvfb sessions. Checks covered local sign-in, 44 plugins, desktop exit and server shutdown. Native Fedora and Arch installs, Wayland, live model calls and remote machines were not tested.

## Credits and disclaimer

**Pi and Pi Roam are the work of [Earendil Inc. and the Pi contributors](https://github.com/earendil-works/pi).** This independent Linux integration is maintained by [omd0](https://github.com/omd0). It is not affiliated with, endorsed by, sponsored by, or supported by Earendil Inc. or the Pi team.

Pi and Pi Roam names, logos, and interface artwork belong to their respective owners. The screenshot shows the app for identification and demonstration. This project claims no ownership of the upstream application, its branding, or third-party components.

The [upstream Pi source](https://github.com/earendil-works/pi/tree/145f6b3a1f9239e82e587ad60a17290227ae1b55/apps/roam) has its own [MIT license](https://github.com/earendil-works/pi/blob/145f6b3a1f9239e82e587ad60a17290227ae1b55/LICENSE). The release packages include the Pi Roam runtime, interface, plugins, icon, and [third-party notices](THIRD_PARTY_NOTICES.md). The original DMG is not distributed. Check the applicable terms before redistributing a build.

This integration is provided **as is**, without warranty. Review the build script before installing and run the app as a regular user. Never post owner links, API keys, or private profile data in an issue.

For Linux packaging bugs or attribution concerns, [contact this repository's maintainer through Issues](https://github.com/omd0/pi-roam-linux/issues). Please don't direct support requests for this unofficial build to the Pi team.
