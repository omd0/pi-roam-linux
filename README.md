<h1 align="center">Pi Roam for Linux</h1>

<p align="center">
  A native <strong>GTK4</strong> window for Pi Roam, built with <strong>WebKitGTK</strong>.<br>
  No Electron, no browser tab, and no system-wide Node.js installation.
</p>

<p align="center">
  <a href="#build-and-install">Build &amp; install</a> ·
  <a href="#using-the-app">Using the app</a> ·
  <a href="#how-it-works">How it works</a> ·
  <a href="#credits-and-disclaimer">Credits &amp; disclaimer</a>
</p>

> [!IMPORTANT]
> **Unofficial community project.** This repository contains the Linux desktop host and Debian build scripts, not Pi Roam itself. You need your own copy of the [supported DMG](#what-you-need). For the original project, visit [Pi by Earendil](https://github.com/earendil-works/pi).

![Pi Roam on Linux in dark mode, with GTK navigation, the full onboarding grid, and the Connected panel](Pi-Roam-GTK-Connected.png)

*The GTK build at 125% text size, using a local test provider. The Home screen fits the window while longer lists scroll independently.*

## What you get

- A dedicated desktop window with Back, Forward, Home, and a native application menu.
- Automatic local sign-in and a separate WebKit session for each Pi profile.
- A launcher in your applications menu, optional tray integration, and the original `pi-roam` CLI.
- A `.deb` you build locally. The app uses your distribution's WebKitGTK instead of bundling Chromium.

## What you need

| Component | Supported configuration |
| --- | --- |
| Platform | Linux x86-64 (`amd64`) with APT and `dpkg` |
| Desktop libraries | GTK ≥ 4.10 and WebKitGTK ≥ 2.52 (API `6.0`) |
| Pi Roam | **1.12.0** · build **202612251826** |
| Input | `Pi-Roam-202612251826.dmg` |
| Output | `pi-roam_1.12.0+202612251826-4_amd64.deb` · about 76 MiB |
| Tested on | Ubuntu 26.04.1 amd64 · GTK 4.22.4 · WebKitGTK 2.52.6 |

Obtain the original macOS disk image from a source you trust and are authorized to use. **You don't need a Mac.** The build checks the exact file, not just its name. Renaming a different release won't work.

<details>
<summary>Expected DMG checksum and offline build inputs</summary>

SHA-256 of `Pi-Roam-202612251826.dmg`:

```text
bcc2e521681e734f4c99288e4ab2f7146f2901696ccc3411885538df3d10d1c2
```

The build normally downloads the Linux x64 archives for Node.js and esbuild. To build offline, put both of these files in `archives/` alongside the `packaging/` directory:

- [`node-v26.15.1-linux-x64.tar.xz`](https://nodejs.org/dist/v26.15.1/node-v26.15.1-linux-x64.tar.xz)
- [`linux-x64-0.28.2.tgz`](https://registry.npmjs.org/@esbuild/linux-x64/-/linux-x64-0.28.2.tgz)

Run `ARCHIVES="$PWD/archives" bash packaging/build.sh`. If either archive is missing, the script will try to download it. The [build script](packaging/build.sh) verifies the hashes in either case.

</details>

## Build and install

### 1. Install build tools

On Ubuntu 26.04:

```bash
sudo apt update
sudo apt install git build-essential pkg-config libgtk-4-dev libwebkitgtk-6.0-dev \
  7zip curl ca-certificates xz-utils python3-pil desktop-file-utils dpkg-dev
```

Check the library versions before building. Older WebKitGTK releases may lack the Navigation API required by the Pi Roam interface.

```bash
pkg-config --modversion gtk4 webkitgtk-6.0
```

### 2. Build as your normal user

```bash
git clone https://github.com/omd0/pi-roam-linux.git
cd pi-roam-linux
```

Place `Pi-Roam-202612251826.dmg` in this directory, next to `README.md`. Then run:

```bash
bash packaging/build.sh
```

The script checks the DMG and its runtime manifest, compiles the GTK host, and builds the package in the current directory. **Don't run the build as root.**

### 3. Install and open

If upgrading, finish any running work and choose **Quit Desktop** first. The close button only hides the window.

```bash
sudo apt install ./pi-roam_1.12.0+202612251826-4_amd64.deb
pi-roam --open
```

You can also choose **Pi Roam** from your applications menu. On first launch, choose a model provider in Pi Roam. No credentials are needed to build the package.

## Using the app

| To… | Use… |
| --- | --- |
| Open or restore the window | `pi-roam --open` |
| Try a separate profile | `pi-roam --open --pi demo` |
| Navigate back, forward, or home | `Alt` + `←`, `Alt` + `→`, `Alt` + `Home` |
| Hide the window without stopping work | Close button or **Hide Window** |
| Quit the desktop but keep the server running | **Quit Desktop** or `pi-roam --open --quit` |
| Stop both the server and the desktop | **Stop Server and Quit** |
| Check the running Pi or find its files | `pi-roam status` · `pi-roam paths` |

For a named profile, pass the same `--pi` name to the other commands. Existing server profiles are reused. WebKit stores its own sign-in data under `pi-roam-gtk` in your XDG data and cache directories, separate from your browser.

> [!TIP]
> If the window can't connect, run `pi-roam status` and `pi-roam paths` to locate the server log. After fixing the problem, choose **Reconnect**. A desktop without a tray can always restore the window from the applications menu.

## How it works

The macOS distribution contains a native Mac window and a portable Pi Roam runtime. This project **replaces the window, not the Pi Roam application**. It doesn't run the macOS executable on Linux.

| Layer | What runs on Linux |
| --- | --- |
| [Desktop](packaging/gtk/main.c) | GTK4 provides the window, navigation buttons, menus, and single-instance behavior. |
| [Web view](packaging/gtk/bridge.c) | WebKitGTK renders Pi Roam's interface and speaks its [desktop bridge protocol](https://github.com/earendil-works/pi/blob/145f6b3a1f9239e82e587ad60a17290227ae1b55/apps/roam/plugins/host-bridge/spec/README.md). |
| [Local connection](packaging/gtk/server.c) | The host starts or reuses the local server and requests a one-time owner link for sign-in on `127.0.0.1`. |
| [Packaging](packaging/build.sh) | The build takes the server, web interface, plugins, and icon from your DMG and supplies Linux builds of Node.js and esbuild. |

**Limits:** This is not a port of the Mac executable, Keychain, Sparkle updater, or Finder drag integration. External links and provider sign-ins may use your browser. Tray support depends on the desktop environment.

**Verification:** The revision 4 package was tested in an isolated GTK session with 44 plugins loaded, local sign-in, navigation, and a loopback provider fixture. Live model calls, external accounts, remote machines, and Wayland were not tested.

## Credits and disclaimer

**Pi and Pi Roam are the work of [Earendil Inc. and the Pi contributors](https://github.com/earendil-works/pi).** This independent Linux integration is maintained by [omd0](https://github.com/omd0). It is not affiliated with, endorsed by, sponsored by, or supported by Earendil Inc. or the Pi team.

Pi and Pi Roam names, logos, and interface artwork belong to their respective owners. The screenshot shows the app for identification and demonstration. This project claims no ownership of the upstream application, its branding, or third-party components.

The [upstream Pi source](https://github.com/earendil-works/pi/tree/145f6b3a1f9239e82e587ad60a17290227ae1b55/apps/roam) has its own [MIT license](https://github.com/earendil-works/pi/blob/145f6b3a1f9239e82e587ad60a17290227ae1b55/LICENSE). See [third-party notices](THIRD_PARTY_NOTICES.md). This repository does not distribute the DMG or a prebuilt Pi Roam package. Check the applicable terms before redistributing anything you build.

This integration is provided **as is**, without warranty. Review the build script before installing and run the app as a regular user. Never post owner links, API keys, or private profile data in an issue.

For Linux packaging bugs or attribution concerns, [contact this repository's maintainer through Issues](https://github.com/omd0/pi-roam-linux/issues). Please don't direct support requests for this unofficial build to the Pi team.
