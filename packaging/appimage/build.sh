#!/bin/bash
# Called with the private staging directory and the package version.
set -euo pipefail
work=$1
app=$work/AppDir
image=$work/packages/Pi-Roam-$2-x86_64.AppImage
here=$(dirname "$(realpath "$0")")
mkdir "$app"
cp -al "$work/root/usr" "$app/usr"
install -m755 "$here/AppRun" "$app/AppRun"
cd "$app"
cp usr/share/applications/com.earendil.PiRoam.desktop .
cp usr/share/icons/hicolor/256x256/apps/pi-roam.png .
ln -s pi-roam.png .DirIcon
desktop-file-validate com.earendil.PiRoam.desktop
LC_ALL=C find usr -type f -print0 | LC_ALL=C sort -z | xargs -0 sha256sum > payload.sha256

# mksquashfs can truncate the output even with -offset. Write the runtime
# into the reserved prefix only after creating the compressed filesystem.
runtime=$work/runtime-x86_64
mksquashfs "$app" "$image" -noappend -all-root -no-progress -comp zstd \
    -offset "$(stat -c %s "$runtime")"
dd if="$runtime" of="$image" conv=notrunc status=none
chmod 755 "$image"
cmp -n "$(stat -c %s "$runtime")" "$runtime" "$image"
test "$("$image" --appimage-offset)" = "$(stat -c %s "$runtime")"
