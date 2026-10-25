# libarm_proxy_skel.so

This first source layer implements the DSP notification callback and the
`arm_proxy_slim` ABI data described in
`docs/contracts/protocols/hvx.md`.

Build it after `libhvx_proxy_stub.so` exists in `work/oss-libs/arm64-v8a/`:

```sh
${ANDROID_NDK_HOME}/ndk-build NDK_PROJECT_PATH=oss \
  APP_BUILD_SCRIPT=oss/libarm_proxy_skel/Android.mk \
  NDK_APPLICATION_MK=oss/Application.mk \
  NDK_OUT=work/oss-obj NDK_LIBS_OUT=work/oss-libs
```

For local ABI checks against the captured dependency, set
`GOODIX_HVX_LIB_DIR` to `work/blobs/vendor/lib64/`. The deliverable build must
use the OSS HVX library output directory instead. The available NDK r27c only
ships Android API 35 sysroot headers; the live device reports API 37. This
library uses only older NDK APIs, but a later toolchain pass should rebuild
against the device API once an NDK exposing API 37 is available.

The host self-check is:

```sh
cc -std=c11 -Wall -Wextra -Werror \
  -Ioss/libarm_proxy_skel/tests/include \
  oss/libarm_proxy_skel/src/arm_proxy_skel.c \
  oss/libarm_proxy_skel/tests/test_arm_proxy.c \
  -o work/test_arm_proxy
work/test_arm_proxy
```

The local NDK build preserves the captured defined and undefined dynamic
symbol names, SONAME, and DT_NEEDED order. `-Bsymbolic` and SysV hash options
also produce the captured SYMBOLIC binding and hash style. LLD emits
`DT_FLAGS: SYMBOLIC BIND_NOW` where the vendor linker emitted separate
`DT_SYMBOLIC` and `DT_BIND_NOW` dynamic entries; the interpreted flags match,
but the tag spelling/layout is not yet identical. The library has not been
loaded with the proprietary DSP proxy on-device.
