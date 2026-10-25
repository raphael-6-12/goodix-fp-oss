# libhvx_proxy_stub.so

This source reproduces the observed HLOS FastRPC wrapper, the exported
`proxy_slim` metadata graph, and the captured CDSP method IDs. The metadata
section is reconstructed from its pointer relocations and scalar contract
values; no machine code is copied.

Build the versioned link stub first, then the Android library:

```sh
oss/libhvx_proxy_stub/build_link_stub.sh "$ANDROID_NDK_HOME"
"$ANDROID_NDK_HOME/ndk-build" NDK_PROJECT_PATH=oss \
  APP_BUILD_SCRIPT=oss/libhvx_proxy_stub/Android.mk \
  NDK_APPLICATION_MK=oss/Application.mk \
  NDK_OUT=work/hvx-obj NDK_LIBS_OUT=work/hvx-libs
scripts/fix_gnu_stack_align.py work/hvx-libs/arm64-v8a/libhvx_proxy_stub.so
```

The link stub exists only to preserve the original `@SDSPRPC` import versions;
it is never copied into the module. The output has the captured SONAME,
DT_NEEDED order, exported/imported dynamic symbol names, SysV hash, and the
same 0x1b0-byte `.data.rel.ro` contents and relocation graph. LLD combines the
original `DT_SYMBOLIC` and `DT_BIND_NOW` entries into `DT_FLAGS: SYMBOLIC
BIND_NOW`; binding behavior is equivalent. The output has non-executable
`PT_GNU_STACK` (alignment `0x10`) and `PT_GNU_RELRO`. NDK r27c's LLD emits
zero stack alignment, so the post-link script validates the arm64 ELF and
changes only that program-header field to match the original.

The host self-check is:

```sh
cc -std=c11 -Wall -Wextra -Werror -fno-pie -no-pie \
  -Ioss/libarm_proxy_skel/tests/include \
  oss/libhvx_proxy_stub/src/hvx_proxy_stub.c \
  oss/libhvx_proxy_stub/src/proxy_metadata.S \
  oss/libhvx_proxy_stub/tests/test_hvx_proxy.c -o work/test_hvx_proxy
work/test_hvx_proxy
```

The library has not been loaded against the device's live DSP proxy. Exact
FastRPC argument layout has static REA evidence but still needs runtime
differential validation before this replacement is installable.
