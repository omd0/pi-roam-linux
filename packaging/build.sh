#!/bin/bash
# Build one or all Linux x86-64 packages from the same verified runtime.
set -euo pipefail
umask 022
cd "$(dirname "$0")/.."
src=$PWD
format=${1:-deb}
case "$format" in
    deb|rpm|archlinux|appimage|all) ;;
    *) echo "Usage: bash packaging/build.sh [deb|rpm|archlinux|appimage|all]" >&2; exit 2 ;;
esac
[[ $(uname -sm) == 'Linux x86_64' ]] || { echo 'Build on Linux x86-64.' >&2; exit 1; }
if [[ $format == all || $format == rpm || $format == archlinux ]]; then
    command -v nfpm >/dev/null || { echo 'Install nFPM for RPM and Arch packages.' >&2; exit 1; }
fi
out=${OUT_DIR:-$src/dist}
mkdir -p "$out"
out=$(realpath "$out")
export PI_VERSION=1.12.0+202612251826 PI_RELEASE=5
export SOURCE_DATE_EPOCH=1798223198
dmg=Pi-Roam-202612251826.dmg
version=$PI_VERSION-$PI_RELEASE
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
root=$work/root
lib=$root/usr/lib/pi-roam
doc=$root/usr/share/doc/pi-roam
modules=$lib/node_modules
node=node-v26.15.1-linux-x64
esbuild=linux-x64-0.28.2.tgz
pkg-config --print-errors --exists 'gtk4 >= 4.10' 'webkitgtk-6.0 >= 2.52'
cc -std=c17 -O2 -D_FORTIFY_SOURCE=3 -Wall -Wextra -Werror -Wformat=2 \
    -Wl,-z,relro,-z,now -fstack-protector-strong -fPIE -pie \
    packaging/gtk/*.c -o "$work/pi-roam-gtk" $(pkg-config --cflags --libs gtk4 webkitgtk-6.0)

fetch() {
    local url=$1 file=$work/${1##*/}
    if [[ -n ${ARCHIVES:-} && -f $ARCHIVES/${url##*/} ]]; then
        cp "$ARCHIVES/${url##*/}" "$file"
    else
        curl -fsSL --proto '=https' "$url" -o "$file"
    fi
    printf '%s  %s\n' "$2" "$file" | sha256sum -c -
}

if [[ ! -f "$dmg" ]]; then
    echo "Place your copy of $dmg in the project root. See README.md." >&2
    exit 1
fi
echo "bcc2e521681e734f4c99288e4ab2f7146f2901696ccc3411885538df3d10d1c2  $dmg" | sha256sum -c -
fetch "https://nodejs.org/dist/v26.15.1/$node.tar.xz" \
    382e7f8a496c242fcfa2063d23d7904cb5b0629a6cb059e26548f047511e41ae
fetch "https://registry.npmjs.org/@esbuild/linux-x64/-/$esbuild" \
    9573bb2233aab0f9ea7647d5cca9726113cc1768de61d66b17267f4db84488f6

if [[ $format == all || $format == appimage ]]; then
    if [[ -n ${ARCHIVES:-} && -f $ARCHIVES/runtime-x86_64 ]]; then
        cp "$ARCHIVES/runtime-x86_64" "$work/"
    else
        gh release download continuous -R AppImage/type2-runtime -p runtime-x86_64 -D "$work"
    fi
    echo "617aa77314d57c8b8e4fae9c3f0b35af7b30d5529cb69e98f64f92510ed98a46  $work/runtime-x86_64" | sha256sum -c -
fi
resources='Pi Roam/Pi Roam.app/Contents/Resources'
sevenzip=$(command -v 7zz || command -v 7z)
"$sevenzip" x -bsp0 "-o$work" "$dmg" "$resources/runtime/*" "$resources/AppIcon.icns"
cd "$work/$resources/runtime"
awk '{sub(/ [0-9]+ /,"  "); print}' MANIFEST | sha256sum --quiet -c -
mkdir -p "$lib" "$doc"
mv pi-roam/node_modules "$lib/"
cp build.json "$doc/"
# pi-env's cross-platform payloads are used for remote machines. Only
# esbuild and Node are specific to the macOS host.
mv "$modules/@esbuild/darwin-arm64" "$work/"
mkdir "$modules/@esbuild/linux-x64"
tar -xzf "$work/$esbuild" -C "$modules/@esbuild/linux-x64" --strip-components=1
echo "e1698a3d5c6c0798fee4fd3b5cc816651f460c63d390a7a26ea4beb0b1884100  $modules/@esbuild/linux-x64/bin/esbuild" | sha256sum -c -
tar -xJf "$work/$node.tar.xz" -C "$work" "$node/bin/node" "$node/LICENSE"
install -m755 "$work/$node/bin/node" "$lib/node"
install -m644 "$work/$node/LICENSE" "$doc/node-LICENSE"
install -m644 "$src/THIRD_PARTY_NOTICES.md" "$doc/"
install -m644 "$modules/esbuild/LICENSE.md" "$doc/esbuild-LICENSE"
install -m644 "$modules/@earendil-works/pi-roam/README.md" "$doc/README.md"
install -Dm755 "$src/packaging/pi-roam" "$root/usr/bin/pi-roam"
install -Dm644 "$src/packaging/pi-roam.desktop" "$root/usr/share/applications/com.earendil.PiRoam.desktop"
install -m755 "$work/pi-roam-gtk" "$lib/pi-roam"
install -m644 "$src/packaging/gtk/home.css" "$lib/home.css"
icon=$root/usr/share/icons/hicolor/256x256/apps/pi-roam.png
mkdir -p "$(dirname "$icon")"
python3 -c 'import sys; from PIL import Image; Image.open(sys.argv[1]).resize((256,256)).save(sys.argv[2])' ../AppIcon.icns "$icon"
desktop-file-validate "$root/usr/share/applications/com.earendil.PiRoam.desktop"

cd "$root"
find usr -type d -exec chmod 755 {} +
find usr -type f -exec chmod u=rwX,go=rX {} +
mkdir -p "$work/packages"

build_deb() {
mkdir DEBIAN
LC_ALL=C find usr -type f -print0 | LC_ALL=C sort -z | xargs -0 md5sum > DEBIAN/md5sums
cat > DEBIAN/control <<EOF
Package: pi-roam
Version: $version
Section: utils
Priority: optional
Architecture: amd64
Maintainer: Local Repack <local@localhost>
Installed-Size: $(du -sk --apparent-size usr | cut -f1)
Depends: libc6 (>= 2.34), libstdc++6 (>= 5.2), libgcc-s1, libatomic1, ca-certificates,
 libgtk-4-1 (>= 4.10), libwebkitgtk-6.0-4 (>= 2.52), libjavascriptcoregtk-6.0-1 (>= 2.52),
 libglib2.0-0t64 (>= 2.74) | libglib2.0-0 (>= 2.74)
Recommends: git, adwaita-icon-theme
Description: Pi Roam GTK4 desktop application, local server and CLI
 Local Linux repack of Earendil's Pi Roam using WebKitGTK and a private Node runtime.
 Launch Pi Roam from the applications menu or use pi-roam in a terminal.
EOF
dpkg-deb --root-owner-group -Zxz -z5 --build "$root" "$work/packages/pi-roam_${version}_amd64.deb"
}

for target in deb rpm archlinux appimage; do
    [[ $format == all || $format == "$target" ]] || continue
    case "$target" in
        deb) build_deb ;;
        rpm) nfpm package -f "$src/packaging/nfpm.yaml" -p rpm \
                 -t "$work/packages/pi-roam-${version}.x86_64.rpm" ;;
        archlinux) nfpm package -f "$src/packaging/nfpm.yaml" -p archlinux \
                 -t "$work/packages/pi-roam-${version}-x86_64.pkg.tar.zst" ;;
        appimage) bash "$src/packaging/appimage/build.sh" "$work" "$version" ;;
    esac
done

cd "$work/packages"
if [[ $format == all ]]; then
    sha256sum ./*.deb ./*.rpm ./*.pkg.tar.zst ./*.AppImage > SHA256SUMS
fi
mv ./* "$out/"
