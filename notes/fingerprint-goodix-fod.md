# fingerprint.goodix_fod.default.so

The wrapper is written against the legacy Android fingerprint module ABI and
the Goodix C++ entry points recorded in
`docs/contracts/symbols/fingerprint.goodix_fod.default.so.txt`. It recreates
the module/device table, core method forwarding, Goodix HIDL registration,
UDFPS `extCmd` handling, the `goodix_ts` input listener, HBM sysfs writes, and
the Xiaomi perf-lock helper.

Build with NDK r27c and the pulled Raphael link dependencies:

```sh
ndk-build \
  NDK_PROJECT_PATH="$PWD/oss" \
  APP_BUILD_SCRIPT="$PWD/oss/fingerprint.goodix_fod/Android.mk" \
  NDK_APPLICATION_MK="$PWD/oss/Application.mk" \
  NDK_OUT="$PWD/work/ndk-hal-out" \
  NDK_LIBS_OUT="$PWD/work/ndk-hal-libs"
```

`VENDOR_LIB64`, `SYSTEM_LIB64`, and `GOODIX_LIBGF_DIR` may be overridden on
the make command line. The first two default to M0's local pulled dependency
closure. `GOODIX_LIBGF_DIR` must contain the replacement `libgf_hal.so`;
the build intentionally fails if it is missing, so it cannot silently link
the proprietary vendor copy.

An earlier ABI smoke build matched the wrapper's exported symbol names,
HMI/TP_VENDOR_LIST/hbm_fd object extents, DT_SONAME, DT_NEEDED ordering, and
dynamic flags. It was linked against the original `libgf_hal.so`, stays under
`work/`, and is not a distributable replacement. Runtime ABI, callbacks, log
output, and syscall behavior remain unverified.
