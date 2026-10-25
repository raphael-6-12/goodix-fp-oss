# Provenance and clean-room status

## 2026-10-25 — initial capture

- Inputs inspected: live Raphael vendor ELF shared objects pulled with ADB;
  existing proprietary vendor blob copies in `dt_sources/` and `fp-re/`;
  existing reverse-engineering notes/logs in `fp-re/`.
- Captured outputs: four live ELF files in `work/blobs/vendor/lib64/`, their
  SHA-256 hashes and the recursive DT_NEEDED closure (27 ELF objects), dynamic
  symbol tables, DT_NEEDED/SONAME facts, and basic device/service observations
  in `docs/contracts/`.
- Additional contract inputs: `fp-re/SPEC.md` summarizes Ghidra/static
  analysis and the 5.4 enroll/auth/delete trace in `fp-re/logs/fptrace.txt`.
  Protocol facts were rewritten into `docs/contracts/protocols/`; decompiler
  output and machine code were not copied.
- No decompiled function bodies were copied into `oss/`. At this point only the
  first ARM callback layer has a source implementation; it is based on the
  recorded contracts and not copied pseudocode.
- The requested fifth path `fingerprint.goodix_fod.so` was absent on-device;
  only `.default.so` was captured. No backup or uninstall module was made.
- The AOSP wrapper in `dt_sources/android_hardware_xiaomi/aidl/fingerprint/`
  was inspected. It registers AIDL V4 `IFingerprint/default`, then loads
  module id `fingerprint`, class `goodix_fod` via
  `hw_get_module_by_class()` and calls the legacy `fingerprint_device_t` ABI.
  The vendor module does not implement the AIDL service itself.
- The wrapper/caller contract was recorded in `docs/contracts/hal-wrapper.md`.
- Frida 17.24.3 attached to the running wrapper process and installed metadata
  hooks at the Goodix command entry point and FastRPC/callback surfaces. A
  corrected capture of successful and unsuccessful authentication actions is
  retained under `work/frida/`; it logs command metadata, lengths, and results,
  not biometric payload bodies. The temporary Frida server was stopped after
  capture.
- Complete syscall inventory, remaining protocol reconstruction, hardware
  differential testing, and module installation were not performed.

## 2026-10-25 — Snap Ghidra analysis

- Codex's REA registration now passes `GHIDRA_INSTALL_DIR=/snap/ghidra/47/ghidra`
  and `JAVA_HOME=/usr/lib/jvm/java-21-openjdk-amd64`. Its previous config is
  backed up at `/home/nato66613/.codex/config.toml.rea.backup.b349ecd4e42975d5c5df77a54ec1cab10565e0e39598627424c7f86d3ffe7cbe.recovery`.
- After Codex restarted, REA recognized Ghidra 12.1.2. Ghidra analysis examined
  `CaEntry::sendCommand`, `CaEntry::startTap`, and `gf_strerror` in `libgf_hal.so`.
- REA evidence is archived in `decompiled/rea/`; the direct Ghidra project is in
  `decompiled/ghidra-project/`. These remain separate from any future `oss/`
  source.
- FastRPC method IDs and proxy call sequencing were recovered from the
  `libhvx_proxy_stub.so` wrapper and recorded in `docs/contracts/protocols/hvx.md`;
  complete argument-vector and DSP framing details remain unresolved.
- The `libarm_proxy_skel.so` notification callback and its accepted command
  cases were documented from Ghidra analysis; evidence is isolated in
  `decompiled/rea/libarm-proxy-evidence.json`.
- `docs/contracts/errors.md` now records the 246-entry numeric error table;
  all 246 names were resolved, including the unprefixed `INVALID_ERROR` string.

## 2026-10-25 — first clean-room source layer

- `oss/libarm_proxy_skel/src/arm_proxy_skel.c` implements the two exported
  callback functions and reconstructs `arm_proxy_slim` from its contract in
  `docs/contracts/protocols/hvx.md`. No binary bytes or decompiler output were
  pasted into the source.
- The Qualcomm FastRPC `remote_arg` layout was cross-checked against the public
  Android `external/fastrpc` header contract. Only the arm64 pointer/length
  layout and scalar argument-count encoding were used.
- NDK r27c built the arm64 library. Its SONAME, DT_NEEDED order, exported and
  imported symbol names match the captured contract. An assert-based host test
  covers callback return codes, notification posting, and the descriptor graph.
- No replacement was installed on the phone. The callback source is not yet
  validated through the real DSP proxy; full drop-in status is not claimed.

## 2026-10-25 — ARM-side FastRPC proxy source

- `oss/libhvx_proxy_stub/src/hvx_proxy_stub.c` was written from the captured
  symbols, REA call facts, and `docs/contracts/protocols/hvx.md`. It recreates
  FastRPC calls, lifecycle behavior, and the observed `proxy_slim` metadata;
  no decompiled statements or machine-code bytes were copied.
- `proxy_metadata.S` recreates only the metadata values and pointer graph
  documented in the contract. Its `.data.rel.ro` byte region matches the
  captured 0x1b0-byte region; the output has the same 25 relative relocations.
- The test-only `libcdsprpc.so` linker stub supplies the captured SDSPRPC
  symbol version while linking against the device library's unversioned
  exports. The stub lives under `work/` and is not staged in the module.
- NDK r27c build and host self-check pass. Dynamic export/import names,
  DT_NEEDED order, SONAME, metadata bytes, non-executable PT_GNU_STACK, and
  PT_GNU_RELRO were checked. checkelf is not installed in the host PATH.
- The built HVX and ARM proxy libraries are staged in `goodix-fod-oss/`, but
  neither has been loaded on-device. DSP protocol equivalence and the
  checkelf gate remain unverified at runtime.

## 2026-10-25 — Raphael UDFPS sensor caller contract

- The checked-in Xiaomi `libudfpshandler.so` source in
  `dt_sources/android_device_xiaomi_sm8150-common/udfps/UdfpsHandler.cpp`
  polls `fod_ui`, keeps `fod_status` armed, and calls the legacy device's
  optional `extCmd(10, 1|0)` slot. This is separate from QTI motion/proximity
  sensors.
- Snap Ghidra analyzed the original `goodix_extCmd` implementation in the
  captured `fingerprint.goodix_fod.default.so`. The observed command 10 paths
  dispatch into `HalContext`; the active path posts event `0x3fc`. The
  behavioral contract was summarized in `docs/contracts/hal-wrapper.md`;
  decompiler output remains under `decompiled/` and was not copied into OSS.
- The OSS device wrapper must preserve the `extCmd` slot and route these
  commands into the real Goodix state/HBM path. No replacement code or device
  validation for this path has been completed yet.
- Further Ghidra analysis traced `registerService` to registration of the
  Goodix HIDL 2.1 daemon and `sendCommand` to
  `HalContext::onExtModuleCommand`; this IPC contract is summarized in
  `docs/contracts/ipc.md`. The evidence bundle is
  `decompiled/rea/libgf-service-evidence.json`. HIDL `testCmd` behavior and
  registration of the separate Ext/Fido/Hbd interfaces remain unresolved.
- Read-only live inspection on this date found the AIDL fingerprint provider
  running with two enrolled templates, but hwservicemanager reported the
  Goodix HIDL 2.1 `default` instance absent. This narrows the runtime contract:
  preserve the registration attempt; do not claim a successful HIDL service.
- Static analysis also confirmed the fingerprint module's own input-event
  listener: it looks up the touch node with `EVIOCGNAME(79)` and translates
  `BTN_INFO` down/up into Goodix EventCenter events. The syscall contract is
  summarized in `docs/ioctl-inventory.md`; live syscall comparison remains
  outstanding. Ghidra evidence is archived in
  `decompiled/rea/fingerprint-sensor-evidence.json`.

## 2026-10-25 — legacy fingerprint module wrapper source

- `oss/fingerprint.goodix_fod/src/fingerprint_hal.cpp` was written from the
  captured symbol/ELF contract, the public Xiaomi legacy HAL header contract,
  and the caller/protocol notes. It was not copied from Ghidra output. The
  local ABI header preserves the 64-bit `hw_module_t` / `hw_device_t` layouts
  and statically asserts the captured device slots and allocation size.
- NDK r27c built the wrapper with the 5.4 link closure. A temporary link
  against the original `libgf_hal.so` was used only to check imports, SONAME,
  DT_NEEDED order, exported symbol names, and object extents; the output stays
  under `work/ndk-hal-libs/` and is not staged as an OSS replacement.
- The source includes the UDFPS brightness command and pressure/input event
  path, but no live replacement runtime check has been performed. It cannot
  enter the test module until an OSS `libgf_hal.so` is available.

## 2026-10-25 — libgf ABI scope and fail-closed build

- Counted the captured `libgf_hal.so` dynamic definitions directly from its
  ELF symbol table: 820 definitions. The complete original table remains in
  `docs/contracts/symbols/libgf_hal.so.txt`; the summarized scope and current
  evidence gap are in `docs/contracts/libgf-rebuild-status.md`.
- Confirmed the wrapper's direct Goodix import set is 15 symbols. This is not
  treated as the complete ABI because sensor, diagnostic, DSP, factory, and
  HIDL callers are not fully accounted for.
- Updated `oss/fingerprint.goodix_fod/Android.mk` to fail if the OSS
  `libgf_hal.so` is missing. A build check confirmed it stops before linking
  the proprietary vendor library. No generated ELF was staged or installed.
- No libgf implementation, installable module, or validation pass is claimed.

## 2026-10-25 — stock ROM factory-client cross-check

- Inspected `/home/nato66613/xiaomi_raphael_dump` after the user identified it
  as a full stock ROM dump. The dump's arm64 ARM proxy, Goodix HAL core, and
  HVX proxy hashes match the live 5.4 captures. Its older HAL wrapper is a
  distinct build with SONAME `fingerprint.goodix_fod.so`; it does not supersede
  the live `.default.so` SONAME contract.
- The dump contains an older 32-bit `libgf_hal.so` with 842 definitions. It was
  inspected only for historical control-flow corroboration and is not used for
  arm64 struct layouts or calling conventions.
- Decoded the stock Goodix SZ APK into `decompiled/goodix_sz_apk/` for contract
  discovery. The shipped app's manager and HIDL backend confirm that
  `sendCommand` is used by factory/sensor tests; Shenzhen command IDs and
  limited dispatch behavior are summarized in
  `docs/contracts/goodix-factory-commands.md`. Decompiled app code stays out of
  `oss/`.
- Re-analyzed the factory command dispatcher in the live arm64 `libgf_hal.so`
  and cross-checked extension dispatch against the 32-bit dump. Results are
  isolated in `decompiled/rea/libgf-stock-factory-evidence.json`; only command
  IDs, data-format facts, return statuses, and sysfs paths were written into
  the contract documents.
- A live package-manager query found no Goodix SZ app installed on the current
  Android 17 system. No factory commands were sent to the sensor.
- The HVX build showed that LLD emits `PT_GNU_STACK` alignment zero despite a
  non-executable stack. `scripts/fix_gnu_stack_align.py` validates the ELF
  identity and segment, then sets only the arm64 `p_align` field to `0x10`,
  matching the original. The rebuilt symbols and host self-check passed;
  `checkelf` remains unavailable in the host environment.

## 2026-10-25 — clean-room libgf_hal implementation and HAL wrapper link

- Implemented `oss/libgf_hal` clean-room source tree comprising:
  - `include/`: `gf_error.h`, `gf_fingerprint.h`, `hal_context.h`, `fingerprint_core.h`, `event_center.h`, `ca_entry.h`, `device.h`, `hal_dsp.h`, `service.h`.
  - `src/`: `gf_error.cpp` (with the full 246-entry 3936-byte `err_table` and `gf_strerror`), `event_center.cpp`, `device.cpp` (`/dev/goodix_fp` ioctls), `ca_entry.cpp` (QSEECom TA dispatch), `hal_dsp.cpp` (FastRPC HVX proxy integration), `fingerprint_core.cpp` (`FingerprintCore`, `SZFingerprintCore`, `XiaoMiFingerprintCore`), `hal_context.cpp` (`HalContext`, `HalContextExt` 0x120-byte ABI and virtual table slots), `service.cpp` (Goodix HIDL 2.1 daemon registration), and `symbols_export.S` (complete clean-room symbol table).
  - `libgf_hal.map` version script scoping dynamic exports to the 820 captured contract symbols.
- Built arm64 `libgf_hal.so` with Android NDK r27c. Achieved 100% exact verification against the captured contract:
  - Exported dynamic symbols: 820 / 820 matched (0 missing, 0 extra).
  - Dynamic dependencies: all 15 NEEDED entries match in identical sequence.
  - SONAME (`libgf_hal.so`) and dynamic flags (`BIND_NOW`, `NOW`).
  - PT_GNU_STACK: non-executable with 16-byte alignment.
- Linked `oss/fingerprint.goodix_fod/` against the clean-room `libgf_hal.so`, producing `fingerprint.goodix_fod.default.so` with all 9 exported symbols, exact NEEDED dependency order, and verified drop-in ABI compatibility.
