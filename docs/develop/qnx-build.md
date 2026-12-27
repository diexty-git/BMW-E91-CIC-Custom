# QNX 6.3 SH4 build checklist

Target: CIC HIGH, SuperH little-endian, QNX 6.3. This is not an NBT ARM build.

## Prerequisites

Use a legitimately obtained QNX 6.3 development environment with the SH target and GCC 3.3.5. Do not commit SDK files, license keys, firmware or proprietary vehicle libraries. The project does not distribute the SDK.

On Windows PowerShell, adjust these example paths to the actual installation:

```powershell
$env:QNX_HOST = 'C:/QNX630/host/win32/x86'
$env:QNX_TARGET = 'C:/QNX630/target/qnx6'
python tools/check_qnx_toolchain.py
```

Python 3.10+ and a host compiler are also required. A successful smoke test verifies the compiler/linker and ELF architecture, not CIC runtime compatibility.

## Build and host tests

From the repository root, follow the README prerequisites for LVGL and graphics:

```
python tools/build_lvgl.py --host
python tools/build_ui.py --host
python tools/run_host_tests.py
python tools/build_gfx.py
python tools/build.py
```

For Linux host validation without a complete SH4 SDK, use
`python tools/run_host_tests.py --host-only` after building the host UI.
This still runs the host graphics, mock MOIP and lifecycle suites; it
explicitly defers only the exported SDK documentation check. The default
(non-host-only) suite still requires the complete SDK to be exported.

Check the build output and out/receipt.txt. Do not use packages from a failed or incomplete build. No build step should deploy to a vehicle.

## Separate diagnostic package

```
python tools/build_check_usb.py
```

This creates out/CFW-check-only-usb.zip without the QNX SDK. CI tests the decoded script with filesystem fixtures. It has not yet been validated on physical CIC hardware.

## Release gates

- Host regression and mutation tests pass.
- Licensed QNX SDK smoke test passes.
- Full SH4 build and ELF/XML/flash budget checks pass.
- Verify firmware-specific HMI ABI and recovery procedure on a bench unit.
- Validate existing plugins and read-only diagnostics before enabling new functionality.

N47 DDE live-data identifiers are not established by N57 testing. Do not assume compatibility or enable diagnostic writes.

## N47 Sport Displays timed smoke build

After the SDK smoke check succeeds, run:

```
python tools/build_n47_sport.py
```

Expected output: `out/n47-sport-sh4/n47-sport-smoke` and `receipt.txt`.
The recipe checks ELF architecture and dynamic dependencies. The executable
requires the matching installed CFW graphics and shared LVGL libraries.
It is a 15-second renderer smoke test, with no ECU access or physical input.
Do not install or run it on a vehicle until target build and bench recovery
checks have passed. Linux CI artifacts are not CIC binaries.

The N47 build-only recipe also produces `out/n47-sport-sh4/n47-sport-recover`, checks its SH executable ABI and dependencies, and records its SHA-256. No installation or vehicle validation is implied.


## Review archive and bench gates

After a successful licensed SH4 build, run:

```
python tools/build_n47_bench_bundle.py
```

The build receipt binds both executables and the exact built UI/LVGL libraries
by SHA-256. The review archive is emitted only if these hashes and ELF
architecture/dependencies match. It contains two renamed review ELF files,
a manifest, receipt and warning; no SDK libraries, USB installer, module
registration, deployment or activation commands. It refuses to overwrite an
existing archive; move the old archive aside before a new build.

Bench validation must be a separate activity on a spare CIC with a confirmed
firmware-specific recovery plan, verified matching graphics provider and
stable power. First establish a baseline and verify the existing plugins.
Do not enable the native Sport menu or diagnostic polling until the matching
firmware, renderer exit/cleanup, graphics restoration and the existing
plugins have been checked. A missing recovery capability, unresolved child
or failed restoration is a stop condition; do not retry activation. Keep
the review archive separate from all installation media.


## Experimental alternate compiler (not the supported QNX SDK)

The hosted `N47 experimental SH4 compiler probe` workflow evaluates the
independent [qnx6-sh4-toolchain](https://github.com/ubis/qnx6-sh4-toolchain)
GCC 13.5 environment. It uses a clean-room sysroot with link stubs rather
than the official QNX SDK. The discovery job resolved the public image tag to a digest. The subsequent
probe uses that pinned digest, runs the compiler in a restricted container,
links the existing N47 mathematical regression source, and compiles the timed
renderer and recovery sources to relocatable objects without linking them.
It checks ELF metadata and emits a JSON receipt. It does not execute or upload
target binaries or objects,
build CFW, generate a USB package, or validate the CIC ABI at runtime.
The official GCC 3.3.5 release build remains unchanged.

Upstream CFW also documents a different isolated `type=app` ABI:
[isolated apps](https://github.com/josemalm32/cic-plugin-framework/blob/main/docs/develop/apps.md).
Its modern SH4 GCC compiles a dependency-free app library that needs the
matching QNX-built `cicfw-app` host and supervisor. That host is not
present in this fork's current runtime. Do not mix the app ABI with the
existing native plugin API or assume a successful compiler probe permits
the use of arbitrary modern toolchain binaries on CIC.


The separate `N47 experimental SH4 link check` workflow attempts to link
the timed renderer, recovery helper and matching UI/LVGL libraries against
the clean-room link stubs. It checks the resulting dependency sets, ELF
types and SysV hash sections, then publishes only a JSON receipt. The
receipt includes the interpreter, ELF flags, relocation types and dynamic
imports/exports of our own build, distinguishing required from weak
imports. It allows a private availability comparison against the supplied
CIC system libraries; matching symbol names alone is not ABI proof. This is
a link experiment, not the supported CFW build or a release. No loading,
graphics-provider compatibility, firmware, diagnostic or hardware
verification follows from it.


## Virtual CIC bench preparation

The separate `IDEmu CIC host emulator preparation` workflow builds the
Linux host QEMU 11.1.2 with the pinned public
[IDEmu](https://github.com/herrbimmer/IDEmu) CIC board patches. It verifies
that the binary lists the `cic` machine and records host dependencies.
The build runs on Ubuntu 24.04 and rejects a required glibc symbol version
above 2.39. The host ABI receipt records the build and required versions;
other host library dependencies still need to be checked before execution.
The workflow additionally checks actual CIC board initialization through
QMP on standard input/output with the SH7785 CPU paused. It records a
receipt for the machine, CPU and successful quit without loading firmware
or opening controller sockets.
The host artifact contains no BMW firmware, guest image, CFW installer
or N47 target files. Corresponding patched QEMU source is supplied as a
separate artifact.

A guest boot requires the two SWFL packages of the expected version
(`swfl_000003a6.bin.008_090_002` and `swfl_00000417.bin.008_090_002`)
provided by an entitled user outside the public repository. Keep firmware,
real vehicle reports and built guest images out of Git and public CI.
An emulator machine listing is not a guest boot or a graphics, MOIP,
recovery or real-vehicle compatibility test. The next bench action
requires a lawful firmware input and a separate isolated environment.


The separate synthetic host tests workflow runs the pinned upstream
CIC filesystem, language/controller and portability unit tests on a hosted
Linux runner; firmware-dependent tests are expected to skip. The controller
requires working local Unix datagram sockets, which restricted executors
may prohibit. These tests do not boot a guest.

For a privately supplied pair of SWFL files, the host-side intake check is:

```
python tools/check_idemu_inputs.py /private/path/to/swfl
```

This checks expected names, file type and bounded size and reports SHA-256.
It does not prove that the names describe authentic firmware, parse or boot
a guest. Keep the actual input directory and its receipt private; never
use real firmware in the repository's synthetic tests or public workflows.

## Native Windows CIC Lab host runtime

The Windows workflow builds the pinned IDEmu CIC SH4 machine with MSYS2
MinGW-w64 and packages the native executable, runtime libraries and embedded
Python. It tests paused board initialization outside the MSYS2 environment.
Only host-side components, source and synthetic tests are published. Real
SWFL inputs and guest boot logs remain private. This host runtime is not
an installation package for a CIC unit.

The Windows checkout excludes the upstream command-line helper `tools/cic/con.py`
from its working tree because Windows reserves the basename CON. Full source
is retained in the separate Git archive; neither the board build nor the
CIC Lab runtime uses that optional helper.

The Windows build fetches the complete Git objects without checking out the
reserved filename, then extracts the safe working paths from the pinned
archive. No changes are made to the original Git source tree.

The source stage now builds both the complete original archive and a
Windows-safe working archive on Linux. Windows verifies both checksums,
extracts the working archive and includes the unmodified original source
archive alongside the QEMU source.
