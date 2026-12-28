# Third-party notices

## Pi and Pi Roam

The Linux packages contain the Pi Roam runtime, interface, plugins, and icon from the build input. The reference release identifies upstream commit [`145f6b3`](https://github.com/earendil-works/pi/commit/145f6b3a1f9239e82e587ad60a17290227ae1b55). This is an independent community build. Earendil Inc. and the Pi contributors do not endorse, sponsor, or support it. All names, marks, and artwork remain the property of their respective owners.

The following notice is from the [Pi source repository at that commit](https://github.com/earendil-works/pi/blob/145f6b3a1f9239e82e587ad60a17290227ae1b55/LICENSE). It applies to upstream Pi source, not as a blanket license for this repository, the DMG, product names, or logos.

```text
MIT License

Copyright (c) 2026 Earendil Inc.

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```

## Linux components

The build uses [Node.js](https://nodejs.org/) and [esbuild](https://esbuild.github.io/). Their license texts are included as `node-LICENSE` and `esbuild-LICENSE` alongside this notice in `usr/share/doc/pi-roam`. The original package directories and their notices are retained under `usr/lib/pi-roam/node_modules`. [GTK](https://www.gtk.org/) and [WebKitGTK](https://webkitgtk.org/) are system dependencies. Each component remains subject to its own license. `LicenseRef-Pi-Roam-Linux` in package metadata identifies this collection of notices, not a new grant of rights.

## AppImage runtime (AppImage only)

The AppImage embeds the [type 2 runtime](https://github.com/AppImage/type2-runtime/tree/fedfad51acc2860b2916a1eef32ba4a500ff31ef). Its [build instructions](https://github.com/AppImage/type2-runtime/blob/fedfad51acc2860b2916a1eef32ba4a500ff31ef/BUILD.md) and [license](https://github.com/AppImage/type2-runtime/blob/fedfad51acc2860b2916a1eef32ba4a500ff31ef/LICENSE) identify the corresponding sources and linked components.

```text
MIT License

Copyright (c) 2004-23 probonopd

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.

The AppImage runtime executable contains statically linked code from
the following third party libraries, which are licensed under
the following terms:

* musl libc, licensed under the terms of
  https://git.musl-libc.org/cgit/musl/tree/COPYRIGHT
* libfuse, licensed under the terms of
  https://github.com/libfuse/libfuse/blob/master/LGPL2.txt
* squashfuse, licensed under the terms of
  https://github.com/vasi/squashfuse/blob/master/LICENSE
* libzstd, licensed under the terms of
  https://github.com/facebook/zstd/blob/dev/LICENSE
* zlib, licensed under the terms of
  https://zlib.net/zlib_license.html
```
