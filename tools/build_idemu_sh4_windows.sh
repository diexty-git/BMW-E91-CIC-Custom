#!/usr/bin/env bash
# Build the native Windows host emulator only; no BMW inputs or guest boot.
set -euo pipefail
[[ "${MSYSTEM:-}" == MINGW64 ]]
root="$(cd "$(dirname "$0")/.." && pwd)"
idemu="$(cd "${1:?pass pinned IDEmu source}" && pwd)"
full_source="$(realpath "${2:?pass complete original IDEmu source archive}")"
dest="$root/out/idemu-sh4-windows"
revision=b6bb8087b423184a814d82c1344d4a5c8d931310
version=11.1.2
hash=731b5681e4bb18be313231579b8efd0296c5b015fa36dc533874b639ba838016
[[ "$(tr -d '\r\n' < "$idemu/REVISION")" == "$revision" ]]
[[ -f "$full_source" ]]
[[ ! -e "$dest" ]]
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
tarball="$work/qemu-$version.tar.xz"
curl --fail --location --retry 3 --connect-timeout 30 "https://download.qemu.org/qemu-$version.tar.xz" -o "$tarball"
echo "$hash  $tarball" | sha256sum --check
QEMU_BUILD_DIR="$work" bash "$idemu/tools/qemu/build-sh4-windows.sh"
exe="$idemu/bin/qemu-system-sh4.exe"
mkdir -p "$dest/bin" "$dest/source" "$dest/host-receipts" "$dest/third-party"
cp "$exe" "$dest/bin/"
# Record and copy the transitive MSYS2 MinGW runtime dependencies. No MSYS
# environment is required on the recipient machine.
ldd "$exe" | tee "$dest/host-receipts/dependencies.txt"
if grep -qi 'not found' "$dest/host-receipts/dependencies.txt"; then exit 1; fi
# Use the builder's documented dependency resolution, and do not copy system DLLs.
while IFS= read -r lib; do
  [[ -f "$lib" && "$lib" == /mingw64/bin/* ]]
  cp "$lib" "$dest/bin/"
  pkg="$(pacman -Qoq "$lib")"
  pacman -Qi "$pkg" > "$dest/third-party/$pkg.txt"
  if [[ -d "/mingw64/share/licenses/$pkg" ]]; then
    cp -R "/mingw64/share/licenses/$pkg" "$dest/third-party/"
  fi
done < <(awk '/\/mingw64\//{print $3}' "$dest/host-receipts/dependencies.txt" | sort -u)
# Preserve dependency package identities and licenses with the runtime.
pacman -Q > "$dest/host-receipts/msys2-packages.txt"
"$dest/bin/qemu-system-sh4.exe" --version | tee "$dest/host-receipts/version.txt"
"$dest/bin/qemu-system-sh4.exe" -machine help | tee "$dest/host-receipts/machines.txt"
grep -Eq '^cic[[:space:]]' "$dest/host-receipts/machines.txt"
(cd "$dest" && sha256sum bin/* > host-receipts/sha256.txt)
# Keep corresponding upstream source plus all Windows-specific build/patch
# scripts; this is the unmodified complete source tarball used by the build.
cp "$tarball" "$dest/source/"
cp "$root/tools/build_idemu_sh4_windows.sh" "$dest/source/"
cp "$work/sh4-src/qemu-$version/COPYING" "$dest/host-receipts/QEMU-COPYING"
cp "$full_source" "$dest/source/IDEmu-$revision.zip"
cat > "$dest/source/SOURCE.txt" <<INFO
QEMU $version original source: https://download.qemu.org/qemu-$version.tar.xz
Original SHA-256: $hash
IDEmu revision: https://github.com/herrbimmer/IDEmu/tree/$revision
The accompanying IDEmu source ZIP contains tools/qemu/build-sh4-windows.sh,
src/cic/build.sh, all CIC patches and every Windows build script. These
are the exact sources used for this host-only build.
MSYS2 dependencies and license notices are in host-receipts/ and third-party/.
Sources and recipes: https://github.com/msys2/MINGW-packages
INFO
