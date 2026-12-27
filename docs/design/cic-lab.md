# CIC Lab — virtual development bench

CIC Lab is a separate, noncommercial host application for developing CIC
plugins. It does not install firmware on a real head unit. It retains a
pinned IDEmu/QEMU SH7785 engine with the original licenses, and uses an
independent control plane, UI, review inventory and diagnostic reports.
The host build has no dependency on the proprietary QNX SDK; target plugin
builds still require their separately validated ABI and toolchain.

## Architecture

- **Engine:** the pinned IDEmu source revision and QEMU 11.1.2 CIC board
  patches. Native Windows x64 QEMU is built with MinGW-w64 and bundled
  with its needed runtime DLLs and corresponding source.
- **Lab control plane:** local Python process, explicit lifecycle state,
  virtual image preparation, simulator controls and bounded logs. No
  listener on a public interface.
- **Interface:** own dashboard displaying the guest framebuffer,
  virtual controller, lifecycle, review packages and local bug reports.
- **Inputs:** the user supplies the two SWFL packages of version 008_090_002.
  Validation and copying are private. Firmware, derived guest images,
  traces, credentials, VIN and customer data are not stored in Git.
- **Test plugins:** review archives are fingerprinted and checked before
  being stored in a private inventory. This stage never extracts or
  executes their contents. Target activation is a separate gate.
- **Bug reports:** local ZIP with test metadata, reproduction description
  and bounded redacted log tails. The operator checks it before sharing.
  No automatic upload, firmware or plugin binaries.
- **Headless mode:** file-only serial and framebuffer, no virtual
  controller sockets; this is suitable for baseline boot validation
  where network sockets are restricted.
- **Interactive mode:** local virtual controller transport only. No
  physical vehicle access.

## Milestones

1. Pin QEMU/IDEmu, build native Windows runtime and validate paused SH7785.
2. Implement and test the independent control plane and dashboard.
3. Validate the baseline guest using user-supplied SWFL in a private
   environment and confirm interactive controller input.
4. Compare linked target ABI metadata with stock system libraries;
   establish exact graphics provider and target runtime compatibility.
5. Introduce a separate lab-only execution gate for explicitly approved,
   ABI-validated test plugins, with clean image copies and rollback.
6. Reproduce failures using local reports; do not activate DDE or write
   any physical CIC without independent verification.

The virtual guest emulates missing physical peripherals imperfectly.
A successful virtual boot is not a real-vehicle compatibility claim.
IDEmu is PolyForm Noncommercial 1.0.0; QEMU and corresponding board
patches have their separate GPL terms. Preserve original notices,
complete corresponding source and the pinned dependency versions.
