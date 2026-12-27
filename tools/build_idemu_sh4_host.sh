#!/usr/bin/env bash
# Build the host-side emulator, without any BMW firmware or guest execution.
set -euo pipefail

root="$(cd "$(dirname "$0")/.." && pwd)"
idemu="$(cd "${1:?pass the pinned IDEmu source checkout}" && pwd)"
dest="$root/out/idemu-sh4-host"
version=11.1.2
idemu_revision=b6bb8087b423184a814d82c1344d4a5c8d931310
qemu_hash=731b5681e4bb18be313231579b8efd0296c5b015fa36dc533874b639ba838016

[[ "$(git -C "$idemu" rev-parse HEAD)" == "$idemu_revision" ]]
[[ -f "$idemu/src/cic/build.sh" ]]
[[ ! -e "$dest" ]]
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
tarball="$work/qemu-$version.tar.xz"
src="$work/qemu-$version"
build="$work/build"
curl --fail --location --retry 3 --connect-timeout 30 \
  "https://download.qemu.org/qemu-$version.tar.xz" -o "$tarball"
echo "$qemu_hash  $tarball" | sha256sum --check
tar -xJf "$tarball" -C "$work"

# Apply the project's documented QEMU patches for the CIC board before Kconfig.
CIC_QEMU="$src" CIC_BUILD="$build" CIC_PATCH_ONLY=1 bash "$idemu/src/cic/build.sh"
mkdir -p "$build"
(
  cd "$build"
  "$src/configure" --target-list=sh4-softmmu --without-default-features \
    --enable-tcg --disable-docs --disable-werror --disable-tools \
    --disable-guest-agent --disable-rust --disable-install-blobs --disable-download
  ninja -j 4 qemu-system-sh4
)
machine="$build/qemu-system-sh4"
mkdir -p "$dest/bin" "$dest/source"
"$machine" --version | tee "$dest/version.txt"
"$machine" -machine help | tee "$dest/machines.txt"
grep -Eq '^cic[[:space:]]' "$dest/machines.txt"
ldd "$machine" | tee "$dest/dependencies.txt"
if grep -q 'not found' "$dest/dependencies.txt"; then
  echo 'Missing host dependency' >&2
  exit 1
fi
# The host binary must not depend on a newer glibc than Ubuntu 24.04.
max_glibc="$(readelf --version-info "$machine" | grep -oE 'GLIBC_[0-9]+(\.[0-9]+)+' | sort -Vu | tail -n 1)"
[[ -n "$max_glibc" ]]
printf '%s\n' "$max_glibc" 'GLIBC_2.39' | sort -VC
printf '%s\nMaximum required glibc symbol version: %s\n' "$(getconf GNU_LIBC_VERSION)" "$max_glibc" | tee "$dest/host-abi.txt"
install -m 755 "$machine" "$dest/bin/qemu-system-sh4"
sha256sum "$dest/bin/qemu-system-sh4" | awk '{print $1"  bin/qemu-system-sh4"}' > "$dest/sha256.txt"
cp "$src/COPYING" "$dest/COPYING"
cat > "$dest/SOURCE.txt" <<INFO
Host emulator only. No BMW software, flash image or SWFL packages, no guest boot.
QEMU source: https://download.qemu.org/qemu-$version.tar.xz
Original source SHA-256: $qemu_hash
IDEmu source: https://github.com/herrbimmer/IDEmu/tree/$idemu_revision
IDEmu notice: https://github.com/herrbimmer/IDEmu/blob/$idemu_revision/NOTICE
The separate source artifact contains the complete patched QEMU source
and the host build script. QEMU is GPL; see COPYING.
INFO
cp "$root/tools/build_idemu_sh4_host.sh" "$dest/source/"
cp "$idemu/NOTICE" "$dest/IDEmu-NOTICE"
# The complete corresponding source accompanies the binary artifact.
XZ_OPT=-T2 tar -cJf "$dest/source/qemu-$version-idemu-patched.tar.xz" -C "$work" "qemu-$version"
