# Third-party notices

## Pi and Pi Roam

The Linux build uses a copy of Pi Roam supplied by the person running the build. The reference release identifies upstream commit [`145f6b3`](https://github.com/earendil-works/pi/commit/145f6b3a1f9239e82e587ad60a17290227ae1b55).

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

The local build downloads [Node.js](https://nodejs.org/) and [esbuild](https://esbuild.github.io/). The generated package includes the Node.js license at `/usr/share/doc/pi-roam/node-LICENSE` and retains the runtime's package directories and their notices. [GTK](https://www.gtk.org/) and [WebKitGTK](https://webkitgtk.org/) are system dependencies. Each component remains subject to its own license.
