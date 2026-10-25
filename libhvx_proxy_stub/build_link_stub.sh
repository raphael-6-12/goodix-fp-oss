#!/bin/sh
set -eu

ndk=${1:?usage: build_link_stub.sh /path/to/android-ndk}
root=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
triple=aarch64-linux-android
clang="$ndk/toolchains/llvm/prebuilt/linux-x86_64/bin/${triple}35-clang"
out="$root/work/hvx-link-stubs/arm64-v8a"
mkdir -p "$out"
"$clang" -shared -fPIC -nostartfiles \
    -Wl,-soname,libcdsprpc.so \
    -Wl,--version-script,"$root/oss/libhvx_proxy_stub/link-stubs/libcdsprpc.map" \
    "$root/oss/libhvx_proxy_stub/link-stubs/libcdsprpc_stub.c" \
    -o "$out/libcdsprpc.so"
