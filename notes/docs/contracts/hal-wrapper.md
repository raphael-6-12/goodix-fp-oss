# AOSP AIDL-to-legacy HAL contract

## Service and module selection

- The service manifest in
  `dt_sources/android_hardware_xiaomi/aidl/fingerprint/android.hardware.biometrics.fingerprint-service.xiaomi.xml`
  declares AIDL `android.hardware.biometrics.fingerprint` version 4 at
  `IFingerprint/default`.
- The AIDL `Fingerprint` implementation tries legacy module classes in a fixed
  order. It selects `goodix_fod` after `goodix:gf_fingerprint` and before
  `goodix_fod6` on this configuration.
- For the Goodix FOD entry it uses module id `fingerprint`, then calls
  `hw_get_module_by_class("fingerprint", "goodix_fod", &module)`. The module
  loader resolves the installed vendor library; on the captured device that
  is `fingerprint.goodix_fod.default.so`.
- It calls the module's `open`, casts the result to legacy
  `fingerprint_device_t`, and registers `Fingerprint::notify` with
  `set_notify`. The AIDL service boundary is in this AOSP process; the vendor
  library implements the legacy module and device interface.

## Calls passed through to the vendor device

- Session construction calls `set_active_group(userId,
  /data/vendor_de/<userId>/fpdata/)`.
- With the legacy (non-`IMPL_V2`) path, challenge, enroll, authenticate,
  enumerate, remove, authenticator-ID, and cancellation use the corresponding
  `fingerprint_device_t` operations. Enroll uses a translated `hw_auth_token_t`,
  the user ID, and a 60-second timeout; authenticate passes operation ID and
  user ID. AIDL `ICancellationSignal.cancel()` delegates to `Session::cancel()`,
  which calls the legacy device's `cancel` operation and reports AIDL
  `Error::CANCELED` on success. The UI used in the live device session did not
  expose a cancel control, so this path is source/static evidence, not a live
  cancellation trace.
- `libudfpshandler.so` is loaded by the AOSP wrapper as a separate UDFPS
  handler. It opens `fod_status` for writing and polls `fod_ui`; changes call
  the vendor device's optional `extCmd(10, 1|0)`. This callback is not an AIDL
  method and does not mean the vendor library registers an AIDL service.
- On Raphael, `dt_sources/android_device_xiaomi_sm8150-common/udfps/UdfpsHandler.cpp`
  defines command 10 as the nit/FOD illumination control: parameter 1 while
  `fod_ui` is active, parameter 0 when it clears or the handler cancels. The
  handler also depends on the legacy device's standard `notify` callback for
  sensor events; its current `onFingerDown`, `onFingerUp`, and `onAcquired`
  methods only log or do nothing. Keep `extCmd` in the replacement device
  structure and preserve its return behavior. Static analysis of the original
  `goodix_extCmd` shows command 10 dispatching into the `HalContext` virtual
  interface; the nonzero path also notifies acquired event `0x3fc` (message
  type 1, union payload at byte offset 8), and the zero path invokes the
  corresponding clear operation. Command 11 notifies acquired event `0x3fb`.
  This is a required live UDFPS sensor/display handshake. These calls are
  independent of the QTI motion/proximity sensor HALs.
- This is a proven caller of the wrapper `extCmd` slot, not proof that every
  public `libgf_hal.so` symbol is unused. The OSS `libgf_hal` ABI inventory
  must retain every original dynamic export, including the Goodix HIDL and
  sensor-facing extensions, until all in-tree and runtime consumers are
  accounted for.
- The original module also starts a touch-panel listener thread. Static
  analysis shows it selects an input event node by `EVIOCGNAME(79)`, polls
  `BTN_INFO` (`EV_KEY`, code `0x152`), and posts finger down/up events to
  `EventCenter` only in Goodix work mode. Keep this path in scope alongside
  the UDFPS `extCmd` callback; its detailed device and ioctl contract is in
  `../ioctl-inventory.md`.
- The wrapper uses an AIDL callback to translate legacy `fingerprint_msg_t`
  notifications into session callbacks and AIDL status/error values.

This is the caller contract for the Goodix FOD module. Source inspection is
limited to the checked-in AOSP Xiaomi wrapper and Raphael VINTF manifest; it is
not a claim about every device shipping a library with the same name.
