# Fingerprint IPC contract

## Framework service

The Xiaomi fingerprint service exposes the AIDL
`android.hardware.biometrics.fingerprint` V4 instance `IFingerprint/default`.
It is the AOSP service process; it loads this vendor library as the legacy
`fingerprint.goodix_fod` HAL module. The OSS module must preserve that
`hw_module_t` / `fingerprint_device_t` boundary and the optional `extCmd`
callback used by `libudfpshandler.so` (see `hal-wrapper.md`).

## Goodix HIDL service

The original module calls `goodix::registerService(HalContext*)` during
`open()`. Static analysis shows this enters `registerHwbinderService`, creates
the `GoodixFingerprintDaemon` singleton and calls
`vendor.goodix.hardware.biometrics.fingerprint@2.1::IGoodixFingerprintDaemon::registerAsService`.
The registration call omits a service name, which selects generated HIDL's
`default` instance argument. A live check on 2026-10-25 found the AIDL
fingerprint provider running with two enrolled templates, but
`hwservicemanager` returned `not found` for
`vendor.goodix.hardware.biometrics.fingerprint@2.1::IGoodixFingerprintDaemon/default`.
Therefore the OSS must preserve the registration attempt and its result/logging;
successful HIDL service availability is not an observed runtime requirement on
this boot.

The checked-in Raphael HIDL definitions are the wire contract:

- `initCallback` and `setNotify` install the `IGoodixFingerprintDaemonCallback`.
- `testCmd(cmdId, vec<uint8_t>)` returns a signed debug status.
- `sendCommand(cmd, vec<uint8_t>)` returns a signed status and `vec<int8_t>`.
- Callback methods report enroll, acquire, authenticate, error, remove, test
  command and daemon-message events.

Ghidra analysis confirms `GoodixFingerprintDaemon::sendCommand` forwards its
command and input vector to `HalContext::onExtModuleCommand`, then returns the
status and output vector through the HIDL callback. `extTestCallback` forwards
extension test results to the registered callback. The `testCmd` implementation
path is not yet identified in the shipped binary; it must not be stubbed or
assumed equivalent from the interface declaration alone.

The HIDL source tree also declares Ext, Fido and Hbd interfaces. The current
`libgf_hal.so` dynamic dependencies and observed registration path identify the
2.1 `IGoodixFingerprintDaemon` service; whether the other interfaces are
registered by other vendor processes or runtime-loaded modules remains to be
verified. Their declarations are not evidence that this module implements
them.

The stock dump contains the Goodix SZ factory application. Its manager sends
`testCmd(int, byte[])` through the Xiaomi Goodix framework binder, while its
HIDL backend invokes `IGoodixFingerprintDaemon::sendCommand(int32_t,
vec<uint8_t>, callback)`. This is a confirmed shipped client of the extension
path. Its Shenzhen command names and IDs are recorded in
`goodix-factory-commands.md`; request/response byte layouts remain unknown.
The app is not installed on the currently connected Android 17 system, but its
factory-test contract remains relevant to compatibility with stock tooling.

## Evidence boundary

The AIDL contract comes from the checked-in Xiaomi wrapper and manifest. The
Goodix HIDL method definitions come from
`dt_sources/android_hardware_xiaomi/interfaces/goodix/hardware/biometrics/fingerprint/2.1/`.
The implementation facts above come from static analysis of the captured
Raphael 5.4 ELF and are archived in
`decompiled/rea/libgf-service-evidence.json`. No decompiler output is source
for the OSS implementation.
