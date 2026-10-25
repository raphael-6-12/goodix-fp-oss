# libgf_hal.so

This core library provides the Goodix fingerprint HAL runtime, coordinating
device ioctl communication, QSEECom TEE communication with the `gfraph` TA,
CDSP FastRPC execution through `libhvx_proxy_stub.so`, the EventCenter message
loop, and the legacy HAL wrapper interface slots.

## Clean-room source structure

- `include/`: ABI definitions for `HalContext`, `FingerprintCore`, `EventCenter`,
  `Device`, `CaEntry`, `HalDsp`, `Service`, `gf_error`, and `gf_fingerprint`.
- `src/gf_error.cpp`: full 246-entry numeric error lookup table (`err_table`,
  3936 bytes) and `gf_strerror()`.
- `src/hal_context.cpp`: `HalContext` and `HalContextExt` with the captured
  0x120-byte object layout, virtual method slots (including UI ready, UI vanished,
  and HBM triggers).
- `src/fingerprint_core.cpp`: Core biometric dispatching (`preEnroll`, `enroll`,
  `postEnroll`, `authenticate`, `cancel`, `remove`, `enumerate`, `setActiveGroup`,
  `isWorkMode`).
- `src/event_center.cpp`: Event queue and state event dispatch.
- `src/ca_entry.cpp`: QSEECom app lifecycle (`gfraph`), modified command header
  framing, sequence numbering, and ION carveout management.
- `src/device.cpp`: Goodix SPI ioctl wrapper (`GF_IOC_INIT`, `RESET`, `ENABLE_POWER`,
  `ENABLE_SPI_CLK`, `DISABLE_SPI_CLK`, `ENABLE_IRQ`, `DISABLE_IRQ`).
- `src/hal_dsp.cpp`: Runtime FastRPC dispatch to `libhvx_proxy_stub.so`.
- `src/service.cpp`: Goodix HIDL 2.1 daemon registration.
- `src/symbols_export.S` & `libgf_hal.map`: Full 820 dynamic symbol contract
  and version script matching the original ELF export table.

## Building with NDK r27c

```sh
${ANDROID_NDK_HOME}/ndk-build NDK_PROJECT_PATH=oss \
  APP_BUILD_SCRIPT=oss/libgf_hal/Android.mk \
  NDK_APPLICATION_MK=oss/Application.mk \
  NDK_OUT=oss/libgf_hal/obj NDK_LIBS_OUT=oss/libgf_hal/libs
python3 scripts/fix_gnu_stack_align.py oss/libgf_hal/libs/arm64-v8a/libgf_hal.so
```

The output matches all 820 exported symbols, the exact 15-entry NEEDED dependency
order, SONAME, BIND_NOW/NOW flags, and 16-byte stack alignment.
