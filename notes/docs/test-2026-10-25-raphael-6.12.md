# On-device test of the prebuilt OSS libraries (raphael, kernel 6.12)

firebird11, 2026-10-25.

## Setup

- **Device:** faf4fc5d, crDroid 17, kernel 6.12 f6ac53d96d79.
  - Stock vendor HAL: `android.hardware.biometrics.fingerprint-service.xiaomi` (hardware/xiaomi AIDL wrapper) with one enrolled print.
- **What was tested:** the four prebuilt libraries from `ksu_module/system/vendor/lib64/`:
  - `libgf_hal.so`, sha256 `870c45b40a24…`;
  - `libarm_proxy_skel.so`;
  - `libhvx_proxy_stub.so`;
  - `hw/fingerprint.goodix_fod.default.so`, build-id `8e708361…`.
- **Method:** the libraries were bind-mounted one by one over `/vendor/lib64/…`, labelled `same_process_hal_file`, followed by `stop/start vendor.fingerprint-default`. The KSU module was not installed and the phone was not rebooted. Unmounting restores the stock files.

## Result

The startup path works up to the first UDFPS command:

1. The AIDL wrapper opens the module `goodix_fod`.
2. `[HalDsp] loaded libhvx_proxy_stub.so valid=1`
3. `[HalContext] HalContext::init enter`
4. `[Device] open /dev/goodix_fp success fd=6 netlink=0`
5. QSEECom loads `gfraph` (app id 8): `[CaEntry] QSEECom_start_app gfraph success`.
6. FastRPC opens the CDSP user PD (domain 3) and `libproxy_skel.so`.

Then the process **SIGSEGVs and crash-loops**: init restarts it, and after 4 exits in 4 minutes it is flagged as an updatable crashing process.

```
#00 pc 0x3e9c  fingerprint.goodix_fod.default.so   (in ext_cmd)
#01 pc 0x28bc  libudfpshandler.so  (UdfpsHandler thread)
3e90: adrp x8, 0x6000 ; ldr x8, [x8,#0x730]   // g_context
3e98: ldr  x0, [x8,#0x10]                     // extension_context(g_context) -> NULL
3e9c: ldr  x8, [x0]                           // vtable load -> SEGV
```

**Cause.**
- At startup `libudfpshandler` (hardware/xiaomi) sends `extCmd(10, 0)`, "HBM or green spot vanished", because `fod_ui` reads 0. The stock HAL logs `[goodix_extCmd]receive MIUI cmd=10, param=0` here as well.
- `ext_cmd()` in `fingerprint_hal.cpp` dereferences `extension_context(g_context)` without a check.
- The OSS `libgf_hal` never creates the extension/stage object at `HalContext + 0x10`, so the pointer is NULL.

**Suggested fixes.**
1. Create the extension object (the `HalContextExt` stage with the UI-ready, UI-vanished and HBM slots) in `HalContext::init()`, as the stock library does before the wrapper finishes opening.
2. Guard `ext_cmd()`: if the stage is NULL, log the command and return 0.

Even with both fixes, enroll/authenticate are still stubs (no `gfraph` commands), so the sensor will not work yet.

## Kernel side

- `/dev/goodix_fp` opened fine.
- `netlink=0` is printed: the OSS HAL had not asked for or bound the netlink route yet.
  - On 6.12 the driver needs one netlink message from the HAL (protocol 25) before it sends any `GF_NET_EVENT_IRQ`. See `kernel-6.12-contract.md`.

## Cleanup

- All four bind mounts were removed and the stock HAL restarted. It opens `goodix_fod` normally.
- The enrolled print is intact: `dumpsys fingerprint` shows `prints: count 1`.
