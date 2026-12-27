# Changelog

## Unreleased — installer safety

- Document the distinct CIC Lab development bench architecture, its native host runtime, private test boundaries and safe bug-report workflow.

- Prepare the pinned IDEmu source archives on Linux and verify their checksums before Windows extraction; Git for Windows also rejects the reserved filename during archive creation.

- Materialize the pinned IDEmu tree from its archive instead of using Windows Git checkout, which also rejects reserved names in sparse checkouts. Preserve the original source objects.

- Use a Windows-safe sparse checkout of the pinned IDEmu source: exclude the reserved Windows console filename from the working tree while preserving it in the complete source archive.

- Prepare native Windows x64 CIC Lab host build with pinned IDEmu and QEMU sources, bundled Python, runtime DLLs and a paused-board smoke test. No BMW software or guest execution in public CI.

- Include required and weak dynamic imports, visible exports, interpreter, ELF flags and relocation types in the alternate SH4 link metadata receipt, for private comparison against an independently provided CIC guest. No firmware or guest binaries are uploaded.

- Verify initialization of the paused CIC machine and its SH7785 CPU via QMP stdio, without firmware, network devices or controller sockets. Publish a host-only JSON receipt.

- Run the pinned upstream IDEmu CIC synthetic host tests on a hosted Linux runner separately from the emulator build; real firmware is not used.

- Pin the IDEmu host build to Ubuntu 24.04 and verify the host executable's glibc symbol requirement does not exceed 2.39; record its ABI for compatible cloud hosts.

- Add a bounded private SWFL input receipt tool that requires both expected package filenames, rejects symlinks, empty or changed files, and fingerprints the bytes without extracting or authenticating the firmware. CI uses synthetic files only.

- Add a hosted preparation workflow for the Linux IDEmu SH4 emulator using pinned public QEMU source and IDEmu patches. Verify the host binary exposes the CIC machine, and provide corresponding source; no BMW firmware, guest execution or vehicle installation.

- Add a separate experimental hosted link check for the N47 timed renderer, recovery helper, and matching UI/LVGL libraries using the pinned alternate compiler. It verifies ELF architecture, dependencies and SysV dynamic symbol hashes; only metadata may be published, not the binaries.

- Accept file-backed executable sections emitted by modern GCC even when the default .text section is empty; reject invalid section ranges in experimental object receipts.

- Restrict the legacy QNX GCC 3.x LVGL integer typedef to the legacy compiler so modern clean-room headers retain their own standard integer types. The LVGL contract fingerprint is regenerated from the configuration.

- Pin the experimental compiler image by digest after discovery and extend the probe to compile (not link) the timed renderer and recovery source against the shared LVGL headers. Report relocatable ELF metadata only.

- Add a separate, noninstallable compiler experiment using the clean-room SH4 QNX-target GCC image. The hosted job compiles the N47 calculation test, verifies its ELF and dependencies, records the resolved image digest, and never executes or publishes the target binary.

- Add an offline validator for existing experimental N47 candidate identity reports; report only structural status, response size and fingerprint, without inferring an ECU variant, exposing the raw response or enabling diagnostics.

- Preserve the full constituent timestamp span of compound OBD torque and require both endpoints to align with RPM for estimated power; a valid torque need not imply valid power.
- Fix Linux host MOIP executable naming and the fake graphics provider initializer; add explicit host-only suite mode, with the full exported SDK documentation check deferred until an actual SDK is built.

- Reject late data source callbacks even if they report success; close the source and clear the telemetry mailbox. Sources remain responsible for bounded cooperative cancellation.

- Add a review-only N47 SH4 archive recipe with explicit noninstallable metadata, validated ELF dependencies and SHA-256 linkage to the exact built SDK libraries. No SDK libraries or installation scripts included.
- Reject older responses after structurally valid but implausible OBD readings; add power, boost and timestamp boundary regression tests.

- Integrate the decoded-data mailbox with the renderer lifecycle. Explicit, cooperative worker sources share the process-local identity gate, sample at most once per second, clear readings on failure and stop before the display is destroyed. No DDE source is configured by the target executable.

- Add Linux-only offline OBD Mode 01 replay into the Sport Displays telemetry mailbox, with strict ECU, PID, payload and timestamp checks. Standard actual-percent and reference torque must be fresh and paired; missing or stale samples hide their gauges. No change to the CIC identity-only diagnostic policy.
- Sport Displays host preview now shows simulated drive frames and interpolated gauge pointers; the source is explicitly labelled and estimated power is distinguished from measured torque.

- Add worker-only native launch adapter using optional IPC spawn callback, bounded path and close-on-exec endpoints. Host mock fork test does not verify QNX descriptor mapping; module registration remains pending.

- Add optional tail callback spawn_logged_ipc to native host ABI, forwarding explicit IPC mapping through runtime. Existing callbacks unchanged; target SDK validation pending.

- Add internal QNX log spawn variant with explicit child descriptor 3 mapping. Legacy three-descriptor spawn path retained. Not exposed to modules until target SDK semantics and tests are established.

- Document native renderer launch contract and descriptor inheritance blocker: existing spawn_logged maps only standard descriptors and closes stdin; do not assume private IPC inheritance on QNX.

- Add worker thread for supervised native IPC pump with monotonic clock and explicit cancellation, plus real child host test. Launch, HMI-safe cancellation handoff and recovery integration remain pending.

- Connect native mailbox to child IPC supervision via bounded worker pump; host fork test verifies visible/key/STOP sequence. Worker launch and independent cancellation wiring remain pending.

- Add native mailbox with nonblocking HMI trylock, terminal failure on contention and worker-owned STOP. Caller must independently cancel worker on HMI failure; not registered yet.

- Add native HMI event adapter with capability and ABI checks, normalized key validation and terminal STOP on hide. No module registration or worker launch yet.

- Connect optional inherited nonblocking IPC descriptor to timed N47 renderer smoke executable. Require explicit visible before graphics acquisition; STOP, hide, invalid packet or app exit ends renderer. ECU remains disabled; native launch and target testing pending.

- Add standalone N47 graphics recovery helper using the public provider restore callback, with ABI validation and mock tests. No manual lock removal, automatic invocation or target validation.

- Add monotonic STOP/SIGTERM/SIGKILL escalation to the experimental child supervisor and a stubborn-child host test. Forced termination does not establish graphics recovery.

- Add worker-owned child supervision prototype with nonblocking waitpid, STOP request and SIGTERM fallback on send failure. Host fork test only; bounded escalation and native launch integration remain pending.

- Add experimental nonblocking private socketpair datagram transport and host tests. Child supervision, descriptor inheritance and QNX support remain unverified; send failure requires independent child stop.

- Add bounded single-owner N47 bridge queue, discard pending keys on visibility transitions and fail closed with terminal STOP on overflow. Transport synchronization remains separate.

- Add experimental fixed-size N47 input bridge protocol for normalized key, visibility and stop messages, with strict decoding and host tests. No IPC transport or native module yet.

- Document the N47 target build gate and publish the Linux-only smoke executable as a distinctly labelled CI artifact; check target recipe syntax.

- Add build-only QNX SH4 recipe for the timed N47 smoke executable with ELF and dependency checks; requires licensed QNX SDK, not yet target-built.

- Add a timed 15-second Sport Displays smoke executable using the public graphics provider. No physical input or ECU access; host compile and argument guard only, not a vehicle release.

- Experimental N47 process lifecycle combines display, shell and settings worker; shutdown cancels active identification before releasing UI and overlay. Mock provider only.

- Experimental N47 LVGL display adapter registers a bounded draw buffer, forwards flushes to the public GFX provider and removes the display before releasing the overlay; tested with a mock provider.

- Experimental N47 graphics adapter validates the public GFX ABI, requires 1280x480, accumulates LVGL tiles into a BGRA frame and releases the overlay on close. Mock provider tests only.

- Experimental N47 shell forwards committed settings to the event-driven persistence worker without bypassing diagnostic navigation.

- Experimental N47 shell routes DOWN to diagnostics, PUSH to explicit identification and BACK to return to Sport Displays; settings retain their own key handling. Host integration only.

- Experimental N47 report export helper writes validated raw identity to a caller-verified USB directory without overwriting existing reports; host tests only, not wired to the UI.

- Experimental N47 diagnostic controller connects the LVGL view to a manually triggered worker, defers exit while cancellation is pending and rejects destruction during an active job.

- Experimental N47 diagnostic LVGL view shows identity response, timeout, cancellation and failure without asserting ECU compatibility.

- Experimental N47 Sport Displays: diagnostic worker, process-local session gate, identity-only MOIP integration and bounded raw identity report. Host prototype; no confirmed N47 live-data mapping or vehicle validation.

- Add USB `CFW/check_only` inspection mode.
- Validate package identifiers and retain previous application versions.
- Attempt bootstrap restoration on detected write failures; reject partial baselines.

- Abort flash writes when free space cannot be determined.
- Stop flash replacement on permission or verification errors; report read-only remount failures.
- Reject permission errors in shared file installation.


The version text is `CF_VERSION_TEXT` in [runtime.c](../src/runtime/runtime.c). The minimum ABI a plugin asks for in
`plugin.ini` (`min_framework`) is compared with `CF_FRAMEWORK_ABI`. Both are independent from the major ABIs of the
[runtime](../include/cicfw/runtime.h) and the [module](../include/cicfw/module.h) contracts, which are still V1.

## 0.9.5 — back after camera and PDC

- An app comes back after the camera or PDC view also when the view moved the CIC to its main menu first. Its page is
  opened again, so the iDrive reaches it. The app's own menu page in front after the view no longer closes it.
- An app opened during the view is shown when the view ends.
- MENU during the view: the page may come back once; if the view returns over it, the app stays hidden.
- Camera/PDC guard on HmiMain B1107-501-1123O.

## 0.9.4 — overlay colours

- Direct writes keep the byte order that GF uses in the screen buffer, read back from two known pixels on the first frame.
  In 0.9.3 a black background came out red. The app log states it as `overlay pixel:`.

## 0.9.3 — faster overlay

- Graphics provider: only the pixels that changed are sent to the screen, so a page change no longer sends the whole
  background. The ABI does not change; apps get it without being rebuilt.
- On the first frame the provider times CPU writes to the screen buffer against the GF blit and keeps the faster. The app
  log states it as `overlay path:`.

- Diagnosis SDK (`diag.h`): a session no longer ends because of a registry notice, a MOST error of one ECU or a reply over
  512 bytes, which is truncated. `cicfw_diag_collect` skips MOST errors. Rebuild the app to get it.

## 0.9.2 — installed apps update from the USB

- The USB installer updates the apps that are **already installed** when `plugins/<id>/` on the stick has a higher version, then
  restarts the CIC. It never installs a new app, never goes back to an older version and keeps the previous one if an update
  fails. `CFWINSTALL.TXT` has one `APP_...` line per app. See [installing](user/install.md#app-updates).

## 0.9.1 — BMW list screen, Options menu and popup

- `hmi_screen`: full-width BMW list screen (`hmiState`, state 50) with title, optional label and the module rows.
- `hmi_options`: Options menu of that screen with three entries and a checkbox (actions 118 to 121).
- `hmi_popup`: Yes/No confirmation window over the module list, page or list screen (actions 122 and 123; BACK answers No).
- Each template has a capability bit (8, 16, 32), a host pointer after `hmi_page` and a structure with `struct_size`. Without
  them a module keeps the content in its own list. The bits need the 0.9.1 flash XML, so install CFW 0.9.1 from USB.
- Diagnosis: `cicfw_moip_open_auto` finds the tester that reaches the ECUs of the car and reports the `06/xx` instances
  of the MOIP registry, for cars that do not offer `06/F7`. `CicFwMoip` gains `models`. See [MOIP API](develop/moip-api.md#automatic-route).
- The native demo shows the three templates and their list fallback. See [BMW page](develop/bmw-page.md).
- The first open of an app entry repaints the module rows once the capabilities arrive, so rows that depend on them (such as
  "Probar HMI BMW") appear without reopening the entry.
- The focus that HmiMain sends to the app list while a BMW state or the popup opens no longer counts as a return to the list.

## 0.9.0 — manifest-only menu entries

- Each app entry `R00`..`R15` is now only a flash manifest that loads `CFW.so`. Its XML lives on the HDD in
  `/mnt/hbdebug/cicfw/entries/`.
- Up to **sixteen** app entries (was four). Each costs about 0.5 KiB of flash (was about 12 KiB).
- The bootstrap keeps one state per entry and starts an entry on the HMI thread as soon as its XML is on the HDD, even if the
  HDD mounts after HmiMain.
- Installing 0.9 removes the `Rnn.so` and `Rnn.xml` flash files left by earlier versions.
- See [menu entries](develop/menu-entries.md).

## 0.8.16 — app language

- Native apps receive the last known CIC language (model 238) when they open, reopen or autostart, before their rows are drawn.
  Read it with `parcel_bytes`. Until it is known the module keeps its own default.

## 0.8.15 — logging switch

- **Settings > CFW > Logging** turns logging on and off (file `/mnt/hbdebug/cicfw/logs.on`, off by default).
- Framework and native plugin messages follow the switch at once. Child processes pick it up when they start: reopen a running
  app to change its output. Existing log files are kept.

## 0.8.14 — fullscreen focus

- While an app enters fullscreen, a repeated open of the same route within one second is ignored. A key, a hide, an explicit exit
  or a route change ends this guard.

## 0.8.13 — menu cleanup

- The installer and the package worker remove empty menu folders with `cfwtool` (the CIC has no `rmdir`).
- A failed menu sync on USB stops with code 88 before reporting success or rebooting.

## 0.8.12 — HMI data and menu sync

- Native modules can [subscribe to HMI data](develop/hmi-data.md) in the background.
- BMW entries follow the apps installed on the HDD. Settings refreshes them after install, update and removal, also without USB.
  Restart the CIC to reload the labels.
- Installation compares the staged copy with the USB before activating it. Settings waits for the worker, checks the result and
  rescans the installed version. The USB log export includes the package phases and menu details.

## 0.8.11 — direct native entries

- A native app opens directly from its BMW entry, also right after installation. iDrive BACK leaves it.
- Nonempty lists opened from an app entry get no extra launcher exit.
- Settings keeps **Open** and the optional [Back policy](develop/contracts.md#native-list-navigation).
- License changed to PolyForm Noncommercial 1.0.0.

## 0.8.10 — module Back rows

- Added `CICFW_MOD_EV_BACK_POLICY` and `CICFW_BACK_PROVIDED` for modules that draw their own Back or Cancel row. V1 layout
  unchanged.

## 0.8.9 — disk check, focus and camera guard

- Disk space check and disk report in the installer.
- CIC language read with `readUInt32`.
- The bootstrap also registers the page visibility event (event 11, field 23): the overlay comes back after a phone call even if
  the focus event never returns.
- Camera/PDC guard: while an app owns the screen, reverse camera and PDC views hide it and give it back afterwards.
- A key pressed while the overlay was hidden by a focus loss brings it back.

## Earlier versions

| Version | Framework ABI | What changed |
|---|---:|---|
| 0.8.8 | 4 | lean production installer: no example apps, no shared LVGL/UI on the USB (existing copies kept on upgrade) |
| 0.8.7 | 4 | follows the CIC language (model 238); bilingual installer |
| 0.8.6 | 4 | one BMW entry per app in its own section, **Settings > CFW**, `routes.ini`; no Apps container |
| 0.8.5 | 4 | shared BMW page (`hmi_page`), demo, resource analysis |
| 0.8.4 | 4 | central logging for framework, plugins and child processes |
| 0.8.3 | 3 | `present_rect` and one staging buffer per VFB |
| 0.8 | 3 | agent SDK, shared UI components |
| 0.7 | 3 | shared LVGL, exportable SDK |
| 0.6 | 3 | public graphics interface, normalised input, visibility, lifecycle |
| 0.5 | 2 | installer splash with progress, version check of installed plugins |
| 0.4 | 2 | deferred loading with autostart, first USB installer |
| 0.3 | 2 | native modules, demo, restart offer after install or update |
| 0.2 | 1 | catalog, USB installation, update, removal |
| 0.1 | 0 | portable loader, SH4 bootstrap, reserved events, native list |

## Upgrading a plugin

1. **Dependencies.** An `exec` app runs in its own process. A native module needs framework ABI 2 or higher and loads in HmiMain
   ([plugins](develop/plugins.md)). Change the app version whenever its content changes: versions are compared for equality only.
2. **Extensions.** Graphics (0.6) needs ABI 3; process logging (0.8.4) needs 4; the BMW page (0.8.5) also needs
   `CICFW_HOST_CAP_HMI_PAGE`. Always check `struct_size` and the optional function, and keep a path without the extension.
3. **Graphics.** Follow [graphics and input](develop/graphics-input.md), [LVGL](develop/lvgl.md) and the
   [agent SDK](develop/agent-sdk.md).
4. **Data.** Updating activates the new folder and deletes the old one. Keep persistent data in `data_dir`, never in the install
   folder.
5. **Loaded libraries.** Changing the active version does not unload a mapped native library: restart the CIC.

### Graphics in production (0.8.8+)

CFW installs the graphics provider and the native runtime. A plugin that uses LVGL carries its own **static** copy in its renderer
and ships the licence; the shared LVGL and UI libraries are not on the production USB. Never link LVGL into the native adapter or
the recovery process. The agent kit's graphical template still links the shared UI libraries for host previews.

- Experimental N47 Sport Displays: two pages, BMW palette preview, and validated versioned configuration format (host prototype; no vehicle deployment).

- Experimental N47 Sport Displays: settings view, SDK key handling, configuration persistence and one-shot queue worker; host prototype only, not a CIC release.

- Experimental N47 native module descriptor exposes a disabled Sport Displays menu row; host test verifies no renderer launch. Not packaged or registered on target.

- Add single-worker native launch/supervision session to avoid thread creation after child spawn. Host test covers cancellation before and after launch. Menu remains disabled pending lifecycle integration.

- Add bounded worker-only emergency child cleanup on native session supervision errors; verify forced termination and reaping on host. Graphics recovery and HMI integration remain pending.

- Add conservative graphics recovery eligibility gate for positively reaped abnormal renderer exits. Unknown termination and normal exits do not trigger recovery; helper invocation remains pending.

- Track positive child reap independently of session result, allowing recovery eligibility after confirmed emergency cleanup while rejecting ECHILD.

- Add worker-only bounded recovery helper launch and wait supervision; preserve unresolved PID. Not yet wired to menu or packaged for QNX.

- Integrate worker renderer session and recovery helper with sticky failure blocking and retained child ownership. Host integration test uses real forked mock children. Menu remains disabled.

- Add one-shot native control worker with trylock cancellation and queued fullscreen leave; caller must join off HMI and retain host lease. Menu remains disabled.

- Replace mutex-dependent native cancellation with a one-shot pipe EOF signal; test cancellation while control mutex is held. Target descriptor inheritance still requires validation.

- Route native control visibility and key events through mailbox; hidden view and mailbox failure trigger independent cancellation. Menu activation remains disabled.

- Add nonblocking native control completion observation for HMI, including contention and completion tests. Joining and host lease retirement remain off HMI.

- Add HMI-owned native state transitions with explicit retirement before reuse and sticky shutdown/error gates. Runtime shutdown lease integration remains pending.

- Extend the N47 QNX build-only recipe to compile and validate the separate recovery executable. Native menu remains disabled: runtime down() clears self immediately and cf_mod_open() rewrites the host descriptor, so asynchronous host leases must be retired before reopening.

- Add explicit nonblocking revocation of worker fullscreen-leave callback, serialized with callback invocation. Contention requires deferred shutdown; runtime integration remains pending.

- Add opt-in native host restart gate: a module may prohibit slot reopening after shutdown or failed init, preserving the old host descriptor for worker cleanup. Existing modules retain existing behavior. This is not callback revocation or deferred shutdown; native Sport menu remains disabled.

- Extend runtime module regression tests for opt-in restart gate, live reopen, blocked same/new version reopen after shutdown, and retained host directory.

- Require the runtime restart gate in the disabled N47 native descriptor; explicitly execute runtime module regression tests in installer CI. Renderer launch remains disabled.

- Make native cancellation independent of inherited pipe writers by sending a nonblocking byte and latching cancellation in the worker. Native menu remains disabled.

- Synchronize native cancellation regression with a real forked child readiness signal, ensuring cancellation occurs after child launch with inherited pipe descriptors.

- Bound retries of interrupted native cancellation writes to four attempts, retaining the writer on failure so the owner can retry without losing the cancellation channel.
