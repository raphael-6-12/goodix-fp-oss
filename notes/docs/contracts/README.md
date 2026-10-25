# Goodix FOD contract capture

This directory records facts captured from the live Raphael device. A fact is
not a reconstruction: protocol fields remain explicitly unknown until runtime
tracing or independent source evidence establishes them. Dynamic symbol tables
for the four captured shared objects are in `symbols/`.

## Capture

- Device: Xiaomi Raphael / Qualcomm (`ro.hardware=qcom`), Android 17 / SDK 37.
- Live kernel: `5.4.302-RaphGhost-KSUN-b29e8f247229` (`uname -r`). This is the
  requested 5.4 baseline; the 6.12 contract is a separate later pass.
- Capture method: `adb pull` from `/vendor/lib64` on device serial `67b453ad`.
- The device has `/dev/qseecom`; no `/dev/tee0`, `/dev/tee_*`, or `/dev/mobicore`
  was observed by the capture command.
- `service list` reports `android.hardware.biometrics.fingerprint.IFingerprint/default`.
- The device has `fingerprint.goodix_fod.default.so`; it does **not** have
  `fingerprint.goodix_fod.so` at that path. The relative `.so` symlink is a
  requested package alias, not a separately captured device ABI.
- Captured hashes are in `../../../../work/blobs/SHA256SUMS`. Captured ELF
  files are under `../../../../work/blobs/vendor/lib64/`.
- The stock-ROM cross-check adds a confirmed Goodix HIDL extension client;
  declared command IDs are in `goodix-factory-commands.md`.
- The four captures match the corresponding checked-in proprietary vendor
  files byte-for-byte. The checked-in `fp-re/blobs/vendor/lib64/` folder has
  additional candidate dependencies. `work/blobs/` now contains the 27 ELF
  objects in the recursive `DT_NEEDED` closure; Bionic's `libc.so`, `libm.so`,
  and `libdl.so` resolve through `/apex/com.android.runtime`.

The device-level service is AIDL `IFingerprint/default` (V4, per its VINTF
manifest). Its AOSP wrapper in
`dt_sources/android_hardware_xiaomi/aidl/fingerprint/Fingerprint.cpp` calls
`hw_get_module_by_class("fingerprint", "goodix_fod", ...)`, opens the loaded
module, and passes a legacy `fingerprint_device_t` to its AIDL `Session`.
Therefore `fingerprint.goodix_fod.default.so` implements the legacy v1-style
HAL module ABI; it does not export/register the AIDL service. The wrapper and
vendor module are separate compatibility layers.
The caller details and legacy call mapping are listed in
`hal-wrapper.md`.

`checkelf` and `patchelf` were not available in PATH. Ghidra 12.1.2 is installed
as a Snap and is configured in REA's Codex registration at
`/snap/ghidra/47/ghidra`. Existing trace-backed 5.4 contracts were transcribed
from `../../fp-re/SPEC.md`; Ghidra findings are summarized in the protocol and
error contracts, with raw analysis evidence isolated under
`../../../../decompiled/`.
Frida 17.24.3 attached to the AIDL fingerprint service and installed hooks on
the HAL, QSEE, FastRPC, and DSP callback. A metadata-only capture observed one
successful unlock and wrong-finger attempts; see `protocols/tee.md` and
`protocols/hvx.md`. Cancellation was not available from the tested UI and was
mapped from the AOSP and HAL call sites instead. The ARM callback and FastRPC
proxy sources are under `../../../../oss/libarm_proxy_skel/` and
`../../../../oss/libhvx_proxy_stub/`; neither has been loaded on-device.
