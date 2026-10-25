# Stock ROM cross-check

Source: `/home/nato66613/xiaomi_raphael_dump`, an older stock Raphael ROM
dump. The currently connected Android 17 device remains the authority for the
arm64 replacement ABI.

## Arm64 ELF hashes

| Object | Live 5.4 capture / dump SHA-256 | Result |
|---|---|---|
| `libarm_proxy_skel.so` | `c7cde16336134f624c64bccef36c909d22afba28ba8fdced1244860c3edfed79` | Identical |
| `libgf_hal.so` | `3e449e21d46dabc9d28a9a3ccfa5d3117178a31b8e205a6d39eea0ae4859f412` | Identical |
| `libhvx_proxy_stub.so` | `15e3344bf40e2aea405a78ba9f391bb643006b48d667e76615322fe53663d949` | Identical |
| HAL module | live `.default.so`: `db7a9b050dbb2e68169e86ef95620c1d171ae003a940e152229ac59673f04c03`; dump `.so`: `39ad7c68e46999b4ba842a2dea1474a0cfaf088a97fb1df3f879d43a4a7f3283` | Different builds |

The live HAL module SONAME is `fingerprint.goodix_fod.default.so`; the dump's
older module SONAME is `fingerprint.goodix_fod.so`. Use the live SONAME for the
target replacement.

## Additional stock-only ABI/client evidence

- The dump includes 32-bit `libgf_hal.so` (SHA-256
  `a4ae49c645aadba8e9081edd30941cd77e26a2959ed1334c1a08fd65f72ac8dd`) with
  842 defined dynamic exports. This is a separate ABI and is not a source of
  arm64 layouts.
- Its 32-bit and 64-bit legacy HAL wrappers are the only ELF objects found by
  the `libgf_hal.so` dependency-name scan. The stock Goodix SZ app also uses
  the library indirectly over the Goodix HIDL factory command API.
- `goodix_sz.apk` is package `com.goodix.fingerprint.setting`, version
  `1.0.400.2008211747`. It declares Shenzhen command IDs listed in
  `goodix-factory-commands.md`. The app is not installed on the connected
  Android 17 device (`pm path` returned no package path).
- The stock init rule grants `system` access to `/dev/goodix_fp`, starts the
  fingerprint HIDL 2.1 service, and creates `/data/vendor/goodix`. These are
  corroborating stock configuration facts; they do not override the live 5.4
  kernel node permissions or the current AIDL service state.

Raw APK disassembly is isolated in `../../../../decompiled/goodix_sz_apk/`. Only ABI
and protocol facts have been carried into the contract documents; no APK or
decompiled code is part of `oss/`.
