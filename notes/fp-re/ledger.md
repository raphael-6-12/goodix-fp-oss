# Goodix FOD RE ledger (local only, input to `SPEC.md`)

Sources: libgf_hal.so sha256 3e449e21..f412, fingerprint.goodix_fod.default.so ce2c12a8..1af3 (both = dt_sources derp-17).
Ghidra addresses = file VA + 0x100000.

## Module shim (fingerprint.goodix_fod.default.so)
- fingerprint_device_t (legacy v1 fingerprint.h + extCmd), 0xf0 bytes, tag HWDT, version 0x0201.
  ops: set_notify, pre_enroll, enroll(hat,gid,timeout), post_enroll, get_authenticator_id, cancel,
  enumerate, remove(gid,fid), set_active_group(gid,path), authenticate(opid,gid), extCmd at 0xd0.
- open(): new HalContextExt (0x120 B) + init (virtual +0x10); on failure -EINVAL. Opens
  /sys/class/drm/card0-DSI-1/disp_param RW; goodix::registerService (vendor.goodix HIDL ext);
  perf lock init; starts finger thread.
- finger thread: scan /dev/input/*, EVIOCGNAME(80) in TP_VENDOR_LIST {?, "fts_ts", "goodix_ts"};
  poll POLLIN; input_event type EV_KEY code 0x152: value 1 -> perf boost 500 ms + (if core
  isWorkMode) EventCenter.postEvent(2 = finger down); value 0 -> postEvent(4 = finger up).
- extCmd(cmd,param): cmd&0xff == 10 (NIT): param!=0 -> param 3/4 mapped to 2/3, core vfunc+0x80(param,0),
  log "HBM and Green spot ready", core vfunc+0x40 (UI ready), notify ACQUIRED vendor 1020 (0x3fc);
  param==0 -> core vfunc+0x48 (UI vanished). cmd 11 -> notify ACQUIRED vendor 1019 (0x3fb).
- gf_hal_set_hbm_cyan_status(0|1): writes "0xF0000"/"0x20000" (8 B) to disp_param. (callers: TBD)
- 5.4 trace: EV_KEY 0x152 on goodix_ts, 39 down/up; fod_ui toggles 68.

## QSEE transport (CaEntry)
- startTap: QSEECom_start_app(path from customized params, name list loop -> "gfraph", sb 0x1000).
  IonMemory created; then hmac: start keymaster64 (sb 0x1000), send {u32 0x205, u32 2} 8 B, resp 256 B:
  status u32 then key; shutdown keymaster; TA cmd target 1000 cmd 10 (SET_HMAC), len 0x11c, the
  256 B keymaster response placed at payload +0x1c. Then IonMemory::carveoutIonInit (4 MiB heap14).
- sendCommand(payload,len): sb header 0x40 B (send==resp buffer, QSEECom_send_modified_cmd 32-bit,
  send 0x40 / resp 0x40):
  +0x00 u32 payload PA (patched by qseecom from ifd[0] = {payload ion fd, off 0})
  +0x04 u32 payload len
  +0x08 u32 sequence (per app, ++ each call)
  +0x10 u64 local time of day in ms
  +0x18 u32 0
  +0x1c u32 TA status (out, !=0 = TEE command failed)
  +0x20 u32 carveout PA (ifd[1] = {carveout fd, off 0x20})
  +0x24 u32 second carveout value from getCarveoutIonHandle (TBD: size or fd2)
  payload copied into a fresh ION buffer (IonMemory::allocate(len)), copied back after.
  qseecom error -> 0x41b = TA DEAD -> MsgBus msg 0x13.
- HalContext::invokeCommand: global mutex; payload[0]=0; after call result = payload+0xc;
  payload[0]!=0 -> reinit hook.

## Payload header (all TA commands)
+0 u8 reinit flag (out) | +4 u32 target | +8 u32 cmd | +0xc s32 result (out) | body from +0x10

## Target 1000 (fingerprint core) commands seen so far
| cmd | name | len | body |
| 0 | SET_ACTIVE_GROUP | 0x120 | +0x1c gid, +0x20 char path[256] |
| 2 | PRE_ENROLL | 0x28 | out +0x20 u64 challenge |
| 5 | GET_AUTH_ID | 0x28 | out +0x20 u64 authenticator id |
| 6 | REMOVE | 0x78 | +0x1c gid, +0x20 fid, rest out (TBD) |
| 9 | SAVE_TEMPLATES | 0x24 | +0x1c gid, +0x20 fid |
| 10 | SET_HMAC_KEY | 0x11c | +0x1c keymaster 0x205 response (256 B) |
