# HVX/FastRPC protocol contract

## Captured contract for Raphael 5.4

- `libhvx_proxy_stub.so` has DT_NEEDED entries for `libcdsprpc.so`, `libdl.so`,
  `liblog.so`, `libm.so`, and `libc.so`.
- It exports the proxy and `gf_proxy_*` symbols listed in
  `../symbols/libhvx_proxy_stub.so.txt`.
- The HAL dynamically loads `/vendor/lib64/libhvx_proxy_stub.so`. Its known
  public call surface includes `gf_proxy_dsp_init(fd, length)`, reinit/deinit,
  semaphore access, high/normal DSP clock selection, command send, and result
  retrieval. Several signatures are only partially known; see symbol contract.
- The stub opens the CDSP proxy URI
  `file:///libproxy_skel.so?proxy_skel_handle_invoke&_modver=1.0&_dom=cdsp`
  and registers a 4 MiB carveout with `remote_register_dma_handle_attr(fd,
  4 MiB, 0x10)` (NOMAP).
- Ghidra analysis of the live-captured stub confirmed these
  `remote_handle64_invoke` method IDs:

| Method ID | Operation | Observed arguments |
|---:|---|---|
| `0x02000000` | initialize proxy PD | no argument vector |
| `0x03010000` | send DSP command | one 4-byte command value |
| `0x04010010` | map/unmap physical buffer | one 4-byte operation buffer and one input handle; the handle packs fd in low 32 bits and offset in high 32 bits; length is registered separately |
| `0x05000000` | deinitialize proxy PD | no argument vector |
| `0x06000000` | disable HAP clocks | no argument vector |
| `0x07010000` | set HAP clocks | three 4-byte values; common call `(0, 1000, 0)` |

The archived 5.4 trace independently observes these IDs on the fingerprint
HAL worker (`android.hardwar-9933`): init `0x02000000` once, map
`0x04010010` once, send command `0x03010000` five times, set clocks
`0x07010000` nine times, and disable clocks `0x06000000` nine times. The
observed RPC return values are zero. Trace lengths are 4 bytes for command
arguments and 12 bytes for clock arguments; init/disable have no argument
buffer.

During the 2026-10-25 live unlock/wrong-finger capture, FastRPC method
`0x03010000` ran 7 times, `0x07010000` ran 4 times, and `0x06000000` ran 4
times; all 15 calls returned zero. The ARM callback reported DSP command 2,
result 0 seven times, including on wrong-finger attempts. Initialization was
not observed because the proxy was already initialized before attachment.

- Before mapping, the stub calls `remote_register_dma_handle_attr(fd, length,
  0x10)` and then `remote_register_dma_handle(fd, length)`. The HLOS send
  wrapper retries a failed command once (two total attempts).
- Init order in the stub: initialize a zero-count semaphore, open the proxy
  URI, initialize the proxy PD, register/map the ION buffer. Deinit destroys
  the semaphore, deinitializes the PD, then closes the handle.
- `libarm_proxy_skel.so` exports the CDSP callback `arm_proxy_skel_invoke` and
  `arm_proxy_notify`. The callback accepts only method IDs whose bits 24..28
  are zero, checks that the first remote argument contains at least 8 bytes,
  then reads two 32-bit values `(command, result)`. It returns `0x80000414`
  for a rejected method ID and `0x8000040e` for an invalid/short argument.
- On arm64, a `remote_arg` occupies 16 bytes: a buffer pointer followed by a
  `size_t` byte length. The scalar argument count is the sum of in-buffers,
  out-buffers, input handles, and output handles encoded in the scalar word.
  The callback requires a nonzero count and an 8-byte first buffer.
- The callback stores the DSP result and posts the semaphore for command IDs
  2, 3, 4, and for IDs 5 or 6 only when result is zero. Other notifications
  log an error and do not wake the waiter.
- Known sequencing: init waits for DSP notification, sets high clock
  `(0,1000,0)`, sends command 4, then returns to normal clock. Per auth press,
  the HAL sets high clock, sends command 2 for feature extraction, waits on the
  proxy semaphore/result (up to about 200 ms), then restores normal clock.

The method IDs above are observed from Ghidra analysis of
`libhvx_proxy_stub.so`; callback behavior is from `libarm_proxy_skel.so`.
The complete FastRPC argument-vector schema, domain/handle identity, and
DSP-side framing remain unresolved. Evidence is archived in
`decompiled/rea/libhvx-evidence.json` and
`decompiled/rea/libarm-proxy-evidence.json`.

`arm_proxy_slim` is a 56-byte exported object. Its captured arm64 shape is:

| Offset | Captured value |
|---:|---|
| `+0x00` | `u64 1` |
| `+0x08` | pointer to an 8-word descriptor |
| `+0x10`, `+0x18` | zero |
| `+0x20` | pointer to 16 zero bytes |
| `+0x28` | pointer to `{u64 0x000000080000000f, u64 0}` |
| `+0x30` | pointer to `command\0result\0notify\0`, followed at `+24` by `u32 4` |

The descriptor's captured words are `{self+8, 0x0000000800010000,
0x0000000200000000, 2, strings+24, 4, strings+24, 0}`. This records the
observable pointer graph and constants; the field meanings are not fully
identified. The OSS source reconstructs this data graph from the contract.

The separate exported `proxy_slim` in `libhvx_proxy_stub.so` is also 56 bytes.
Its captured pointer graph is rooted at a `u64 8`, followed by a pointer to an
eight-entry descriptor pointer table; the remaining five root words are zero.
The table points, in order, to metadata records at root-relative offsets
`+0x80`, `+0xa8`, `+0xd0`, `+0xf8`, `+0x120`, `+0x148`, `+0xd0`, and `+0x148`
within `.data.rel.ro`. Root offsets `+0x20`, `+0x28`, and `+0x30` point to
additional data at `.rodata` offsets `0x1e10`, `0x1e20`, and `0x1e50`. The
pointer relocations and raw values are captured, but descriptor record
semantics and their relationship to FastRPC method IDs are not established.
Do not synthesize or reorder this table from the six observed method IDs
alone. Ghidra's `proxy_mapunmap_phys` body establishes the RPC argument
layout: `remote_arg[0]` points to the 4-byte operation value and
`remote_arg[1].handle` is the packed fd/offset value. Before invoking method
`0x04010010`, the wrapper registers `(fd, length)` with
`remote_register_dma_handle`. The full 0x1b0-byte `.data.rel.ro` byte region
and all 25 relative-pointer relocations are reproduced by the OSS metadata
assembly.

## Unknown; do not implement from assumptions

FastRPC domain/handle selection, complete argument layouts, DSP program
identity, and response/error framing have not been fully traced.
No HVX firmware contents are included or requested. A matching exported
surface alone cannot establish wire compatibility.
