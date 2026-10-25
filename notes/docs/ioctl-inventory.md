# Fingerprint kernel interface inventory

## Raphael 5.4 confirmed observations

- `/dev/qseecom` exists and is owned by `system:drmrpc` with mode `0660` on the
  captured device.
- `libgf_hal.so` depends on `libion.so`, indicating an ION user-space
  dependency; actual opens/ioctls are not yet captured.
- `/dev/goodix_fp` uses magic `g`; trace-backed ioctl values from the 5.4
  Goodix driver are:

| ioctl | Value | Meaning | Trace count |
|---|---:|---|---:|
| `GF_IOC_INIT` | `0x80016700` | returns u8 netlink route | 1 |
| `GF_IOC_RESET` | `0x6702` | reset sensor | 40 |
| `GF_IOC_ENABLE_IRQ` | `0x6703` | enable IRQ | 1 |
| `GF_IOC_DISABLE_IRQ` | `0x6704` | disable IRQ | 1 |
| `GF_IOC_ENABLE_SPI_CLK` | `0x40046705` | enable SPI clock | 303 |
| `GF_IOC_DISABLE_SPI_CLK` | `0x6706` | disable SPI clock | 303 |
| `GF_IOC_ENABLE_POWER` | `0x6707` | enable power | 2 |

The 5.4 trace records QSEECom ioctls and ION allocation/sync operations. It
does not record writes to `disp_param`; that node was absent in the live capture.
This table is not a full syscall sequence.

## HAL touch-event listener (static contract)

The original fingerprint module's pressure thread scans `/dev/input/event*`
nodes and queries each name with `EVIOCGNAME(79)` (`0x804f4506`). It selects
`fts`, `fts_ts`, or `goodix_ts`, opens the matching node nonblocking, then
polls and reads 24-byte 64-bit `input_event` records. Live `getevent -il`
inspection on 2026-10-25 found `/dev/input/event3` named `goodix_ts` with key
code `0x152`, confirming this listener's device lookup matches the current
panel.
It reacts only to `EV_KEY` (`type=1`), `BTN_INFO` (`code=0x152`) events. In
Goodix work mode, value 1 posts EventCenter event 2 (finger down) and takes a
500 ms performance lock; value 0 posts event 4 (finger up). This feeds the
Goodix sensor state machine and is distinct from the QTI motion/proximity HAL.
These facts are from static analysis of the captured HAL; syscall tracing of
this listener is still pending.

The corrected live Frida capture during one successful unlock and several
wrong-finger attempts observed these calls from the fingerprint process: 64
`GF_IOC_ENABLE_SPI_CLK` (`0x40046705`), 64
`QSEECOM_IOCTL_SEND_MODFD_CMD_REQ` (`0xc0409704`), 64
`GF_IOC_DISABLE_SPI_CLK` (`0x6706`), and 4 `GF_IOC_RESET` (`0x6702`). All
returned zero. The metadata-only session is archived at
`work/frida/live-capture-corrected-events.log`.

### QSEECom ioctls

The numeric values below are from `fp-re/logs/fptrace.txt`; ioctl names and
encoded request sizes are matched against
`kernel-5.4-debug/include/uapi/linux/qseecom.h`.

| Value | 5.4 request | Encoded argument size | Trace count |
|---:|---|---:|---:|
| `0x9705` | `QSEECOM_IOCTL_RECEIVE_REQ` | 0 | 167 |
| `0x9706` | `QSEECOM_IOCTL_SEND_RESP_REQ` | 0 | 167 |
| `0x9709` | `QSEECOM_IOCTL_UNLOAD_APP_REQ` | 0 | 1 |
| `0xc004970a` | `QSEECOM_IOCTL_GET_QSEOS_VERSION_REQ` | 4 | 2 |
| `0xc0189708` | `QSEECOM_IOCTL_SET_MEM_PARAM_REQ` | 24 | 2 |
| `0xc0209703` | `QSEECOM_IOCTL_SEND_CMD_REQ` | 32 | 265 |
| `0xc0409704` | `QSEECOM_IOCTL_SEND_MODFD_CMD_REQ` | 64 | 304 |
| `0xc048970f` | `QSEECOM_IOCTL_APP_LOADED_QUERY_REQ` | 72 | 2 |
| `0xc0549707` | `QSEECOM_IOCTL_LOAD_APP_REQ` | 84 | 1 |

These totals include non-fingerprint services. The trace attributes 28 modified
command ioctls to the fingerprint HAL thread and 275 to its worker thread;
qseecomd listener receive/response calls account for the 167 pairs. Keymaster
and Gatekeeper generate most of the `SEND_CMD_REQ` total.

## Not yet inventoried

The Goodix ioctl use/counts come from the existing 5.4 enroll/auth/delete
trace summarized in `../fp-re/SPEC.md`; exact per-operation sequence and
argument memory are not reproduced here yet. Current live node observations:

| Path | Live mode / owner | Observation |
|---|---|---|
| `/dev/goodix_fp` | `0666 system:system` | Goodix sensor driver |
| `/dev/qseecom` | `0660 system:drmrpc` | QSEECom |
| `/dev/adsprpc-smd` | `0664 system:system` | CDSP FastRPC |
| `/dev/adsprpc-smd-secure` | `0644 system:system` | secure FastRPC |
| `/sys/touchpanel/fod_status` | `0644 system:system` | FOD touch gating |
| `/sys/devices/platform/soc/soc:qcom,dsi-display-primary/fod_ui` | `0444 system:system` | display FOD state |
| `/sys/devices/platform/soc/soc:qcom,dsi-display-primary/fod_hbm` | `0220 system:system` | HBM control |
| `/sys/class/drm/card0-DSI-1/disp_param` | absent on capture | legacy helper path; not available on this boot |

The stock dump's Goodix SZ factory extension also references
`/sys/class/backlight/panel0-backlight/brightness` and uses
`/sys/class/drm/card0-DSI-1/disp_param` for factory HBM commands. These paths
were not writable/observed through the current live HAL session and are not
part of the live unlock syscall trace. Factory command mapping is in
`contracts/goodix-factory-commands.md`.

The init rules in `dt_sources/android_device_xiaomi_sm8150-common/rootdir/etc/`
set these device/sysfs permissions. 6.12 has a driver in
`kernel-6.12/drivers/input/misc/goodix_fp.c`; compare its semantics separately
after the 5.4 work.
