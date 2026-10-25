# Kernel 6.12 fingerprint contract

Source audit of the 6.12 driver against the msm-5.4 driver, with live checks.
Done by firebird11 on 2026-10-25.

## Sources compared

- **6.12:** `drivers/input/misc/goodix_fp.c` in raphael-6-12/android_kernel_xiaomi_sm8150, branch `raphael-6.12`.
  - Added in 032a4070498a; checked at f6ac53d96d79.
  - DT node `fingerprint-goodix` (`compatible = "goodix,fingerprint"`):
    - `reset-gpios = <&tlmm 37 GPIO_ACTIVE_LOW>`
    - `irq-gpios = <&tlmm 118 GPIO_ACTIVE_HIGH>`
    - `power-gpios = <&tlmm 125 GPIO_ACTIVE_HIGH>`
    - no `vdd-supply`, so the regulator is a dummy.
- **5.4:** Xiaomi `drivers/input/fingerprint/goodix_ta/` (`gf_spi.c`, `gf_spi.h`, `netlink.c`, `platform.c`) of the raphael msm-5.4 kernel.
  - Build flags: `GF_NETLINK_ENABLE`, `SUPPORT_NAV_EVENT` and `GF_PW_CTL` are on; `AP_CONTROL_CLK` is off.

## Live check on 6.12 (faf4fc5d, kernel f6ac53d96d79)

- `/dev/goodix_fp`: `crw-rw-rw- system system u:object_r:fingerprint_device:s0`.
  - Same as on 5.4; set by sm8150-common `init.xiaomi.rc` and `file_contexts`.
- `/proc/net/netlink`: protocol 25 has the kernel socket plus one bound user socket, the vendor HAL.
- `/proc/interrupts`: `msmgpio 118 Edge gf`.
- The stock vendor HAL enrolls and unlocks on this kernel.

## ioctl ABI: identical

Both drivers use magic `'g'` with the same numbers and argument types.
`GF_IOC_INIT` is `0x80016700` (`_IOR u8`) and `GF_IOC_ENABLE_SPI_CLK` is `0x40046705` (`_IOW u32`), matching `ioctl-inventory.md`.

| ioctl | 5.4 | 6.12 |
|---|---|---|
| `INIT` (0) | copies route 25 | same |
| `EXIT` (1) | no-op | no-op |
| `RESET` (2) | reset low 3 ms → high, then 3 ms | same (gpiod active-low) |
| `ENABLE_IRQ` / `DISABLE_IRQ` (3/4) | enable/disable, with a state flag | same |
| `ENABLE_SPI_CLK` / `DISABLE_SPI_CLK` (5/6) | **no-op** (TZ owns the QUP) | no-op |
| `ENABLE_POWER` / `DISABLE_POWER` (7/8) | GPIO 125 high/low; 10 ms after power-up | same |
| `INPUT_KEY_EVENT` (9) | HOME is reported as given; POWER and CAMERA as a click | same |
| `ENTER_SLEEP_MODE`, `GET_FW_INFO`, `REMOVE` (10–12) | no-op | no-op |
| `CHIP_INFO` (13) | copied in, logged only | same |
| `NAV_EVENT` (14) | nav → key click | same map |

- **Gate:** while unpowered, every ioctl except `ENABLE_POWER`/`DISABLE_POWER` returns `-ENODEV` on both kernels. A HAL must therefore send `ENABLE_POWER` before `RESET`/`INIT`.
- **The 303 SPI clock calls in the 5.4 trace:** no-ops on both kernels.

## Netlink: compatible, 6.12 is more tolerant

| | 5.4 | 6.12 |
|---|---|---|
| protocol | 25 | 25 |
| message | 32-byte payload, byte 0 = event | the same |
| HAL port | taken from `nlmsg_pid` in the HAL's first message | taken from `NETLINK_CB(skb).portid` (the real sender port) |
| `GF_NET_EVENT_IRQ` (1) | on every rising edge, 2 s wakelock | the same |
| `FB_BLACK` (2) / `FB_UNBLACK` (3) | sent on DRM blank/unblank while powered | **never sent** |

- The HAL must send one netlink message after binding, so the kernel learns its port. On 5.4, `nlmsg_pid` in the header must hold the bound port id. 6.12 ignores that field.
- Do not depend on FB black/unblack events. The stock HAL works on 6.12 without them. Screen state comes from the UDFPS `extCmd` UI ready/vanished calls.

## Behaviour that 6.12 dropped

1. **Screen-off finger-down key.**
   - On 5.4, the first IRQ after a blank injected a `KEY_RIGHT` click on `uinput-goodix`.
   - 6.12 does not. Screen-off FOD wake goes through `goodix_ts` (FOD gesture / `BTN_INFO` 0x152) and the UDFPS sensor path in hardware/xiaomi.
2. **fasync / `SIGIO`.** 5.4 has `.fasync`, but it never signals with netlink enabled. 6.12 has no fasync.

## Lifecycle differences (no ABI impact)

- **IRQ:**
  - 5.4 requests it at `open()` and disables it at once.
  - 6.12 requests it at probe with `IRQF_NO_AUTOEN`.
  - In both, the IRQ stays off until `ENABLE_IRQ`.
- **open:** both hold reset asserted. 6.12 also enables the dummy `vdd`.
- **last close:** 6.12 turns off the IRQ and power. 5.4 frees the GPIOs and the IRQ.
- **Node names:** `/dev/goodix_fp`, the input device `uinput-goodix` and class `goodix_fp` are the same.
- **sysfs parent:**
  - 5.4: `/sys/devices/platform/soc/soc:goodix_fp`;
  - 6.12: `/sys/devices/platform/fingerprint-goodix`.
  - The sm8150-common `genfs_contexts` wakeup label (`soc:goodix_fp/wakeup`) therefore no longer matches on 6.12. This is cosmetic.

## Not part of this driver

Each of these needs its own check when the reimplementation reaches it:

- QSEECom (`/dev/qseecom`, TA `gfraph`);
- CDSP FastRPC (`/dev/adsprpc-smd*`);
- ION / DMA-BUF;
- the display FOD nodes (`fod_ui`, `fod_hbm`);
- `/sys/touchpanel/fod_status`.

On 6.12, qseecom is the downstream-compatible `misc/qseecom` driver (with SMCInvoke since ca5e5c3fdbc7). The stock HAL's TA calls work on it.
