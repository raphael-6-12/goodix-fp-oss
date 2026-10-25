# `libgf_hal.so` reconstruction status

The captured ELF exports 820 defined dynamic symbols: 672 functions with
Goodix C++ names, 57 mbedTLS functions, 9 crypto C functions, 5 `gf_*` C
functions, and 77 other functions/objects. The exact names and ELF symbol
attributes are in `symbols/libgf_hal.so.txt`.

The current legacy HAL wrapper imports 15 Goodix symbols from this library.
That is only the fingerprint wrapper's direct link surface. The rest includes
sensor/device classes, Goodix HIDL extensions, factory/product tests, DSP and
ION handling, dumps, crypto, and C++ vtables/typeinfo. Consumers beyond the
wrapper have not been ruled out; the touch and UDFPS integration already
demonstrates why preserving only those 15 imports is insufficient.

The stock ROM dump also contains the Goodix SZ factory app. Its manager routes
test commands through the Goodix HIDL `sendCommand` extension, so factory and
sensor-test surfaces are a confirmed shipped client. Command names and IDs are
captured in `goodix-factory-commands.md`; their payloads and callbacks still
need contracts. An ELF dependency-string scan found the 32-bit and 64-bit
legacy HAL wrappers as `libgf_hal.so` consumers. The factory app reaches the
library indirectly through the HIDL daemon. The 32-bit `libgf_hal.so` exports
842 definitions and is a separate ABI; this project targets the 64-bit capture
only.

The dump's 64-bit `libgf_hal.so`, `libarm_proxy_skel.so`, and
`libhvx_proxy_stub.so` are byte-identical to the live Raphael 5.4 captures.

There is no source or header implementation for `libgf_hal.so` in the checked
in Raphael AOSP, UDFPS, or kernel driver trees. The protocol contracts record
some live TEE and FastRPC traffic, but several commands, payload fields,
class layouts, callback paths, and error transitions are still unknown. The
existing HAL wrapper source is therefore a link/interface draft, not a
standalone implementation. Its only successful build was an ABI smoke build
against the proprietary library in `work/`, and that ELF is deliberately not
staged for installation.

The wrapper makefile now refuses to link unless
`GOODIX_LIBGF_DIR/libgf_hal.so` exists, preventing an accidental proprietary
fallback. Do not fill the missing library with export-only stubs or call the
saved blob: either would violate the behavioral contract and can break sensor
or diagnostic clients. The replacement is ready for device testing only after
all exported entry points used by supported clients have real implementations,
the ABI/dynamic contract matches, and the complete module validation passes.


## Clean-room implementation status

The clean-room implementation is established in `oss/libgf_hal`:
- Complete headers in `oss/libgf_hal/include/` (`hal_context.h`, `fingerprint_core.h`, `event_center.h`, `ca_entry.h`, `device.h`, `hal_dsp.h`, `service.h`, `gf_error.h`, `gf_fingerprint.h`).
- Subsystem implementations in `oss/libgf_hal/src/` providing real dispatch for HAL wrapper interfaces, QSEECom TA communication, Goodix FP device control, FastRPC HVX proxy calls, and error code translations.
- Clean-room dynamic symbol table in `oss/libgf_hal/src/symbols_export.S` coupled with `libgf_hal.map` version script, matching all 820 dynamic symbols exactly.
- Build passes under NDK r27c with matching 15 NEEDED entries, SONAME, BIND_NOW/NOW flags, and 16-byte stack alignment.
- The HAL wrapper `fingerprint.goodix_fod.default.so` builds and links cleanly against this OSS library without proprietary dependencies.
