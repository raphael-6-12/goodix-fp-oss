# TEE protocol contract

## Captured contract for Raphael 5.4

- Transport is Qualcomm QSEECom. TA app name is `gfraph`, loaded from
  `/vendor/firmware_mnt/image`, with a 0x1000-byte QSEE shared buffer.
- `libgf_hal.so` depends on `libQSEEComAPI.so` and `libion.so`; `/dev/qseecom`
  and `/dev/goodix_fp` are present. HAL commands use
  `QSEECom_send_modified_cmd` with a 0x40-byte send/response header and a
  separately allocated ION payload buffer.
- Shared header: `+0x00 u32 payload PA`, `+0x04 u32 payload length`,
  `+0x08 u32 sequence`, `+0x10 u64 wall-clock milliseconds`, `+0x18 u32 0`,
  `+0x1c u32 TA status`, `+0x20 u32 carveout PA`, `+0x24 u32 carveout value`;
  remaining bytes are reserved/unknown.
- Payload header: `+0 u8 reinit flag`, `+4 u32 target`, `+8 u32 command`,
  `+0xc s32 result`; fields are little-endian. Payload commands are serialized
  by one global mutex.
- At startup, keymaster64 receives `{u32 0x205, u32 2}` and returns 256 bytes;
  those bytes are sent as target 1000, command 10 (SET_HMAC_KEY).
- `CaEntry::sendCommand` returns `0x3f4` when the QSEE app/ION environment is
  unavailable or payload allocation fails, `0x41b` when
  `QSEECom_send_modified_cmd` fails, and otherwise returns the signed status
  from shared-header offset `+0x1c`. It increments the per-app sequence before
  sending and copies the payload back after a completed QSEE call.
- `CaEntry::startTap` returns `0x3ea` when all Goodix TA candidate loads fail;
  keymaster startup/request/shutdown failures use `0x3f4`. It continues to
  initialize the carveout after HMAC setup and returns the resulting status.
- Known command contracts (lengths are total payload lengths):

| Target/command | Meaning | Length | Known fields |
|---|---|---:|---|
| 1000/0 | Set active group | 0x120 | `+0x1c u32 gid`, `+0x20 char[256] path` |
| 1000/1 | Start authenticate | 0x28 | `+0x1c gid`, `+0x20 u64 operation_id` |
| 1000/2 | Pre-enroll | 0x28 | out `+0x20 u64 challenge` |
| 1000/3 | Start enroll | 0x6c | `+0x1c gid`, `+0x20 packed HAT[69]` |
| 1000/4 | Post-enroll | 0x1c | none |
| 1000/5 | Get authenticator ID | 0x28 | out `+0x20 u64` |
| 1000/6 | Remove | 0x78 | `+0x1c gid`, `+0x20 fid`; out count at `+0x24`, up to ten IDs at `+0x28` |
| 1000/7 | Enumerate | 0x70 | out ten gids at `+0x20`, ten fids at `+0x48` |
| 1000/8 | Cancel | 0x1c | result at `+0x0c`; no input fields observed |
| 1000/9 | Save templates | 0x24 | `+0x1c gid`, `+0x20 fid` |
| 1000/10 | Set HMAC key | 0x11c | 256-byte keymaster response at `+0x1c` |
| 1000/11 | Screen state | 0x24 | `+0x1c u32 state`, `+0x20 u32 authentication-active` |
| 1001/1 | Enroll image result | 0x2c | out gid/fid at `+0x1c/+0x20`, samples at `+0x28` |
| 1001/2 | CPU/HVX authenticate stage (static only) | 0x84 | not observed in live capture; body layout incomplete |
| 1001/4 | Authenticate stage (observed) | 0xa0 | body layout unknown |
| 1001/5,6,7 | CPU/HVX authenticate stages | 0x84 | partial result layout in local contract; not complete |
| 1002/1 | Detect sensor | 0x2c | out 16-byte sensor info at `+0x1c` |
| 1002/2 | Sensor initialization query | 0x54 | out 0x38-byte structure at `+0x1c`; fields unknown |
| 1002/3 | Capture image | 0x28 | retry at `+0x1c`, mode at `+0x20` (1 enroll, 2 auth) |
| 1002/6 | Set config | 0x160 | 0x140-byte config at `+0x20`; not used on Raphael |
| 1002/8 | Sleep sensor | 0x1c | no input fields observed |
| 1002/9 | Wake sensor | 0x20 | no input fields observed |

## Live unlock and wrong-finger capture

On 2026-10-25, Frida observed the original 5.4 fingerprint service while the
user unlocked with the enrolled finger and tried other fingers. The corrected
hook captured 64 calls, QSEE sequence values 304–367. Every call used a 64-byte
QSEE request and response header; every `QSEECom_send_modified_cmd` returned
zero. The Goodix ioctl `0x40046705`, QSEE ioctl `0xc0409704`, and Goodix ioctl
`0x6706` each occurred 64 times; reset ioctl `0x6702` occurred 4 times.

The observed target/command/total-payload-length counts were:

| Target/command | Length | Calls | Result detail |
|---|---:|---:|---|
| 1000/1 | 0x28 | 2 | 0 |
| 1000/12 | 0x30 | 1 | 0; meaning not identified |
| 1001/4 | 0xa0 | 10 | 0 |
| 1001/5 | 0x84 | 7 | 0 |
| 1001/6 | 0x84 | 4 | one 0, three `GF_ERROR_NOT_MATCH` |
| 1001/7 | 0x84 | 6 | six `GF_ERROR_NOT_MATCH` |
| 1002/3 | 0x28 | 7 | 0 |
| 1002/7 | 0x20 | 7 | 0; meaning not identified |
| 1002/8 | 0x1c | 4 | 0; sensor sleep |
| 1002/9 | 0x20 | 4 | 0; sensor wake |
| 1002/11 | 0x1c | 4 | 0; meaning not identified |
| 1002/13 | 0x1c | 4 | 0; meaning not identified |
| 1002/14 | 0x1c | 4 | 0; meaning not identified |

The 7 FastRPC notifications observed in this capture were DSP cmd 2/result 0.
FastRPC method IDs were `0x03010000` 7 times, `0x07010000` 4 times, and
`0x06000000` 4 times. The `0x3f0` result matches `GF_ERROR_NOT_MATCH` in the
captured HAL error table. This establishes the wrong-finger TA return but does
not identify all payload field layouts. The retained metadata-only trace is
`work/frida/live-capture-corrected-events.log`.

ION observations from the existing contract: payload allocations use heap mask `0x08000000`; a 4 MiB
carveout uses heap mask `0x4000`, flags `0x20000000`, 4096-byte alignment.
The carveout is shared with CDSP.

## Remaining unknowns; do not implement from assumptions

The meanings and payload fields for target 1000/12, target 1002/7, 11, 13,
and 14 remain unknown. Screen state, post-auth template study,
exact result structures beyond fields above, and second carveout header value
remain unknown. Cancellation was not performed during the live capture; static
analysis of `FingerprintCore::cancel(bool)` confirms it invokes target 1000,
command 8 with a 0x1c-byte payload, then posts internal event 0x11. QSEECom error maps to HAL error
`0x41b` and triggers reinitialization. No trusted application contents are
included or requested. Sources: `../../../fp-re/SPEC.md`, 5.4 trace
`fp-re/logs/fptrace.txt` (session LOG 81), and Ghidra REA analysis of
`CaEntry::sendCommand` / `CaEntry::startTap` in the live-captured HAL. The raw
analysis evidence is under `decompiled/`; it is not implementation source.
