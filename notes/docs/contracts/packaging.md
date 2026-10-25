# Module path and ELF-name contract

The 5.4 device capture contains only
`/vendor/lib64/hw/fingerprint.goodix_fod.default.so`. Its DT_SONAME is
`fingerprint.goodix_fod.default.so`. The requested module also provides
`fingerprint.goodix_fod.so` as a relative symlink to the `.default.so` file.
This alias is a packaging requirement, not an independently captured device
file.

The stock-ROM dump instead contains an older `fingerprint.goodix_fod.so` whose
SONAME is also `.so`. Its 64-bit `libgf_hal.so`, `libarm_proxy_skel.so`, and
`libhvx_proxy_stub.so` hashes match the live 5.4 captures exactly, while its
HAL wrapper hash and SONAME differ. The live device ELF remains authoritative
for this module's SONAME contract. The dump's 32-bit `libgf_hal.so` exports
842 definitions versus 820 in the arm64 capture and is reference material
only.

`libarm_proxy_skel.so`, `libgf_hal.so`, and `libhvx_proxy_stub.so` keep their
captured SONAMEs. The ARM proxy build currently matches its captured dynamic
symbol names, SONAME, and DT_NEEDED order. Its dynamic flags have equivalent
meaning, though LLD encodes SYMBOLIC and BIND_NOW in a combined DT_FLAGS entry.

No `DISABLE_CHECKELF` waiver will ship. The replacement
`libhvx_proxy_stub.so` must pass checkelf with valid Android-compatible program
headers and dynamic metadata. Runtime load and FastRPC behavior remain separate
validation gates.

Run `scripts/validate.sh` after all four replacement ELFs and the HAL alias are
staged. It fails closed on missing files, compares exported dynamic symbol
contracts, SONAME/dependency/search-path/dynamic-flag metadata and the alias,
and fails if `checkelf` is unavailable or any ELF fails it. To compare normalized runtime captures,
provide both sides of each pair: `ORIGINAL_LOG` and `REPLACEMENT_LOG`, plus
`ORIGINAL_IOCTL` and `REPLACEMENT_IOCTL`. The supplied capture files should
already have timestamps, PIDs and other run-specific fields normalized.

Current gate: no installable archive is produced because the OSS
`libgf_hal.so` is not implemented yet. See `libgf-rebuild-status.md`; the HAL
wrapper build also fails closed until it can link to that OSS library.
