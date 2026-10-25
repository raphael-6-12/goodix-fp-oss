# Goodix in-display fingerprint (raphael): behaviour and interface spec

Status: v0 (2026-10-19, kondors1995 + Claude). Written from static analysis of the derp-17 vendor blobs
(`libgf_hal.so` sha256 `3e449e21…f412`, `hw/fingerprint.goodix_fod.default.so` `ce2c12a8…1af3`) with REA/Ghidra,
plus a tracefs trace of a 5.4 enroll/auth/delete session (LOG 81).

**Clean-room rule.** This file describes behaviour and the binary interface in our own words.
Decompiler output and disassembly stay in each person's local `fp-re/work/` and are never committed
or used as the source of an implementation. An implementation is written from this file only.

Offsets are byte offsets, little-endian, natural alignment unless marked packed.
"TBD" marks things not yet established.

## 1. What is closed and what we replace

| Piece | Where | Replace? |
|---|---|---|
| `fingerprint.goodix_fod.default.so`: legacy HAL module, finger-down thread, extCmd | vendor/lib64/hw | yes |
| `libgf_hal.so`: Goodix core (state machine, TA protocol, DSP glue, ION) | vendor/lib64 | yes |
| `vendor.goodix.hardware.biometrics.fingerprint@2.1.so`: HIDL extension, used for factory/test only | vendor/lib64 | not needed for enroll/auth (TBD: drop or keep the registerService call) |
| `gfraph` TA (`/vendor/firmware_mnt/image/gfraph.mdt`, b00-b07): sensor driver, matcher, template store | modem firmware partition | no, we talk to it |
| `keymaster64` TA: provides the HMAC key for HATs | firmware | no |
| `libhvx_proxy_stub.so` (HLOS) + `libproxy_skel.so` (CDSP): HVX feature extraction on the CDSP | vendor | no; dlopen'ed, interface in §7 |
| `libQSEEComAPI.so`, `libion.so`, `libcdsprpc.so` | vendor | used as libraries |
| AIDL service `android.hardware.biometrics.fingerprint-service.xiaomi` + `libudfpshandler` | LineageOS hardware/xiaomi + sm8150-common/udfps (open) | unchanged |

## 2. Module ABI (what the AIDL wrapper loads)

The wrapper (`hardware/xiaomi/aidl/fingerprint`, header `fingerprint/include/fingerprint.h`) loads module id
`fingerprint`, class `goodix_fod` and uses the **legacy v1-style** `fingerprint_device_t` with the Xiaomi `extCmd`
extension:

- `common.tag` = HWDT, `common.version` = 0x0201 (FINGERPRINT_MODULE_API_VERSION_2_1). Device struct is 0xf0 bytes.
- Ops: `set_notify`, `pre_enroll`, `enroll(hat, gid, timeout_sec)`, `post_enroll`, `get_authenticator_id`, `cancel`,
  `enumerate`, `remove(gid, fid)`, `set_active_group(gid, store_path)`, `authenticate(operation_id, gid)`,
  `extCmd(cmd, param)`.
- Store path passed by the framework: `/data/vendor_de/<user>/fpdata`; the blob also knows `/data/vendor/goodix/`.
- Notify messages use the standard `fingerprint_msg_t` (types ERROR -1, ACQUIRED 1, TEMPLATE_ENROLLING 3,
  TEMPLATE_REMOVED 4, AUTHENTICATED 5, TEMPLATE_ENUMERATING 6).
- Vendor acquired codes emitted by extCmd: 1019 (0x3fb, "saved layer before lock", cmd 11) and 1020 (0x3fc, HBM ready).

### extCmd
| cmd (low byte) | param | behaviour |
|---|---|---|
| 10 (NIT) | 1 (2..4 also accepted; 3→2, 4→3) | panel lit: core "sensor UI ready", notify ACQUIRED vendor 1020 |
| 10 | 0 | panel dark: core "sensor UI vanished" |
| 11 | any | notify ACQUIRED vendor 1019 |

On raphael `libudfpshandler` polls `fod_ui` and sends `extCmd(10, fod_ui)`; the kernel (SDE FOD dim layer) does the
illumination (see `android_device_xiaomi_sm8150-common/udfps/UdfpsHandler.cpp`).

### Finger down / up
The module runs one thread that:
1. scans `/dev/input/event*` for a device whose `EVIOCGNAME` is one of `goodix_ts`, `fts_ts` (plus one more
   vendor-list entry, TBD; raphael uses `goodix_ts`);
2. reads `struct input_event`; `EV_KEY` with code **0x152**: value 1 = finger down, 0 = finger up
   (GT9886 driver emits this only while `/sys/touchpanel/fod_status` = 1);
3. on down: 500 ms perf boost, then posts event DOWN to the core if an enroll/auth session is active; on up posts UP.

`/sys/class/drm/card0-DSI-1/disp_param` is opened RW at open(); writing `0xF0000` / `0x20000` is an
"HBM cyan" helper not used on the raphael path (fod_hbm is never written, LOG 81).

## 3. TA transport (QSEECom)

- TA: `QSEECom_start_app(&h, "/vendor/firmware_mnt/image", "gfraph", 0x1000)`.
- Every command: `QSEECom_send_modified_cmd` (32-bit ion info), **send = resp = the same 0x40-byte header** at
  the start of the shared buffer; the command payload lives in a separate ION buffer referenced by physical address.

### 3.1 Shared-buffer header (0x40 bytes)
| off | size | field |
|---|---|---|
| 0x00 | 4 | payload PA, patched by qseecom from ion info [0] = {payload fd, offset 0} |
| 0x04 | 4 | payload length |
| 0x08 | 4 | sequence number, +1 per command |
| 0x10 | 8 | wall-clock time of day in ms ((h·3600+m·60+s)·1000 + ms) |
| 0x18 | 4 | 0 |
| 0x1c | 4 | **out**: TEE status (non-zero = TA failed to run the command) |
| 0x20 | 4 | carveout PA, patched from ion info [1] = {carveout fd, offset 0x20} |
| 0x24 | 4 | second value returned with the carveout handle (TBD: length) |

A qseecom error is treated as "TA dead" (HAL error 0x41b) and triggers a full HAL re-init.

### 3.2 Payload buffer
- Allocated per command: `ion_alloc_fd(len rounded up to 4 KiB, align 0, heap mask 0x08000000 = heap id 27
  (qsecom TA heap), flags 0)`, mmap RW, `DMA_BUF_IOCTL_SYNC` start (RW). Payload copied in, sent, copied back, freed.
- Carveout: once at startup, **4 MiB, heap mask 0x4000 (heap 14, spss), flags 0x20000000 (CP_CDSP), align 4096**;
  hyp-assigned to VMID 0x2a by the kernel; shared with the CDSP (§7). This is the allocation 6.12 originally failed (LOG 76-79).

### 3.3 Payload header (16 bytes, every command)
| off | size | field |
|---|---|---|
| 0x00 | 1 | out: "TA wants a HAL re-init" flag (HAL clears it before sending) |
| 0x04 | 4 | target: 1000 core, 1001 algo, 1002 sensor |
| 0x08 | 4 | command |
| 0x0c | 4 | out: result (0 = ok; Goodix error code otherwise) |

Commands are serialised by one global mutex.

### 3.4 Commands
Body offsets are from the payload start.

| target/cmd | name | len | in | out |
|---|---|---|---|---|
| 1000/0 | SET_ACTIVE_GROUP | 0x120 | +0x1c gid, +0x20 char path[256] | |
| 1000/1 | AUTHENTICATE (start) | 0x28 | +0x1c gid, +0x20 u64 operation_id | |
| 1000/2 | PRE_ENROLL | 0x28 | | +0x20 u64 challenge |
| 1000/3 | ENROLL (start) | 0x6c | +0x1c gid, +0x20 hw_auth_token_t (69 B, packed) | |
| 1000/4 | POST_ENROLL | 0x1c | | |
| 1000/5 | GET_AUTHENTICATOR_ID | 0x28 | | +0x20 u64 |
| 1000/6 | REMOVE | 0x78 | +0x1c gid, +0x20 fid (0 = all) | +0x24 count, +0x28 u32 fid[10] |
| 1000/7 | ENUMERATE | 0x70 | | +0x20 u32 gid[10], +0x48 u32 fid[10] (fid 0 = empty) |
| 1000/9 | SAVE_TEMPLATES | 0x24 | +0x1c gid, +0x20 fid | |
| 1000/10 | SET_HMAC_KEY | 0x11c | +0x1c: the 256-byte keymaster response (§3.5) | |
| 1001/1 | ALGO_ENROLL_IMAGE | 0x2c | | +0x1c gid, +0x20 fid, +0x28 u16 samples_remaining (TBD rest) |
| 1001/2 | ALGO_AUTH_IMAGE (CPU only) | 0x84 | see 1001/5 | |
| 1001/5 | ALGO_AUTH stage 1 (CPU feature) | 0x84 | | +0x1c flag "fast path done", +0x2c gid/fid (8 B), +0x3c hw_auth_token_t (69 B) |
| 1001/6 | ALGO_AUTH HVX fast | 0x84 | | 0x3f0 = wait for the DSP |
| 1001/7 | ALGO_AUTH HVX feature 3 / match | 0x84 | | as 1001/5 |
| 1002/1 | DETECT_SENSOR | 0x2c | | +0x1c 16 B sensor info; 0x458 = retry after reset (3×) |
| 1002/2 | GET_CONFIG | 0x160 | | +0x20 config (0x140 B), see §5 |
| 1002/3 | CAPTURE_IMAGE | 0x28 | +0x1c retry index, +0x20 mode (1 enroll, 2 auth) | 0x448 finger already up |
| 1002/6 | SET_CONFIG | 0x160 | +0x20 config | only Visionox panel / F9S; not raphael |

Not yet decoded: the Shenzhen/Xiaomi wake/sleep commands, screen-state, study/template update after auth,
factory/test commands (SZProductTest, HalDump). The 5.4 trace has the exact command sequence for the missing ones
(LOG 81, local raw trace).

### 3.5 HMAC key from keymaster
At startup, after loading gfraph: start `keymaster64` (sb 0x1000), send `{u32 0x205, u32 2}` (8 bytes), receive 256 bytes
(u32 status then key material), shut keymaster down, pass the 256-byte response to SET_HMAC_KEY. Without this the TA
cannot sign HATs.

## 4. State machine (core)

- **Init** (open): open `/dev/goodix_fp` (10 tries, 200 ms apart) → power on → reset → start TA (+HMAC, carveout) →
  sensor wake → DSP init (§7) → DETECT_SENSOR → GET_CONFIG → device IRQ/reset hooks, 10 ms → algo, core, event threads.
  Failure anywhere: sensor sleep, everything torn down, module open returns -EINVAL.
- **Enroll**: ENROLL(gid, hat) starts the session and an enroll timer (timeout_sec). Per finger-down: CAPTURE_IMAGE(1, 0)
  → ALGO_ENROLL_IMAGE → notify TEMPLATE_ENROLLING {gid, fid, samples_remaining}; at 0: SAVE_TEMPLATES(gid, fid).
  Finger-down re-arms the timer. Errors 0x421-0x423 = HW unavailable.
- **Authenticate**: AUTHENTICATE(gid, opid). Per finger-down: DSP high clock (§7 cmd 3) → loop {CAPTURE_IMAGE(2, retry)
  → auth image (§3.4 1001/5→DSP feature→1001/6→[wait DSP]→1001/7, or 1001/2 without DSP) → retry while the core says so}
  → DSP normal clock → notify AUTHENTICATED {gid, fid, hat} or ACQUIRED/not-matched (fid 0).
- **Capture gating** (Xiaomi sensor): before the first capture of a press the HAL waits for "UI ready" (extCmd 10/1),
  polling every 1.5 ms for up to ~1.5 s; aborted by finger-up or cancel. Capture is refused if finger-up already happened.
- **Remove**: REMOVE(gid, fid); one TEMPLATE_REMOVED per returned fid with the remaining count; fid 0 removes all.
- **Enumerate**: ENUMERATE → up to max-fingers entries (config +4).
- **Cancel**: ends the session, stops the timer, notifies ERROR CANCELED (TBD exact order).

Event ids into the core: 2 finger down, 4 finger up (others TBD).

## 5. Config (from the TA, 0x140 bytes)
Returned by GET_CONFIG, owned by the TA. Known fields: +0x04 max fingers per user, +0x32 KPI/timing dump enable,
+0x33 "check UI ready before capture", +0xa4 / +0x108 only touched for SET_CONFIG (not raphael). Rest TBD.
No config file is read from the filesystem.

## 6. /dev/goodix_fp (5.4 `goodix_ta/gf_spi.h`, magic 'g')
| ioctl | 5.4 count (LOG 81) | when |
|---|---|---|
| GF_IOC_INIT 0x80016700 (out u8 netlink route) | 1 | open |
| GF_IOC_ENABLE_POWER 0x6707 | 2 | init / re-init |
| GF_IOC_RESET 0x6702 | 40 | init, detect retry, wake |
| GF_IOC_ENABLE_IRQ / DISABLE_IRQ 0x6703 / 0x6704 | 1 / 1 | init |
| GF_IOC_ENABLE_SPI_CLK 0x40046705 / DISABLE 0x6706 | 303 / 303 | around every TA capture |

The netlink socket (protocol 25) is opened but **no message is sent** on the optical FOD path (no sensor IRQ use).

## 7. CDSP (HVX) via libhvx_proxy_stub.so
dlopen `/vendor/lib64/libhvx_proxy_stub.so`, symbols: `gf_proxy_dsp_init(carveout_fd, carveout_len)`,
`gf_proxy_dsp_reinit`, `gf_proxy_dsp_deinit`, `gf_proxy_get_sem`, `gf_proxy_set_high_dsp_freq(a, b, c)`,
`gf_proxy_set_normal_dsp_freq()`, `gf_proxy_send_cmd_to_dsp(cmd)`, `gf_proxy_get_dsp_result` (signatures beyond arg
count TBD). All calls run on one worker thread; callers wait up to ~200 ms for completion.

- Init: dsp_init(carveout) → wait for the DSP notify → set_high(0, 1000, 0) → send_cmd(4) → set_normal.
- Per auth press: set_high(0, 1000, 0) before, set_normal after; send_cmd(2) = feature extraction (stage between
  1001/5 and 1001/6), completion signalled through the proxy semaphore.
- Inside the stub: opens `file:///libproxy_skel.so?proxy_skel_handle_invoke&_modver=1.0&_dom=cdsp`, registers the
  carveout with `remote_register_dma_handle_attr(fd, 4 MiB, 0x10 = NOMAP)`: the CDSP gets the **physical address**
  (LOG 78/79/81).

## 8. Files and properties
- Read: `/vendor/firmware_mnt/image/gfraph.*`, `keymaster64.*`; `/dev/goodix_fp`; `/dev/input/event*`;
  `/sys/class/drm/card0-DSI-1/disp_param`; props `sys.panel.display`, `persist.vendor.sys.fp.device`,
  `ro.vendor.extension_library` (perf lock).
- Calibration in `/mnt/vendor/persist/goodix/` (`BMatrix.so`, `caliParamsInfo.so`, `chartbase.so`) is **not opened by
  the HAL**: the TA reads it itself through qseecomd's listener (qseecomd file/RPMB ioctls during enroll, LOG 81).
  Templates are stored the same way. Both stay opaque to us.

## 9. Open items before implementing
1. Decode the remaining command sequence on the phone: uprobe `libgf_hal.so` `CaEntry::sendCommand` (file offset 0x254d8; x1 = payload in HAL memory, x2 = length) fetching +4/+8 (target/cmd) and the first body words, plus a return probe for the result. Covers wake/sleep, screen state and post-auth study commands.
2. Exact gf_algo enroll/auth result layouts beyond the fields above.
3. Whether the TA requires the factory/production-test commands at boot (believed not).
4. Error code table (gf_error, 1000+).
