# Raphael 5.4 kernel contract for Goodix FOD

This records the active 5.4 device contract from the existing enroll/auth
trace, device state, and source-tree permission rules. It is not a 6.12 audit.

## Required interfaces

- `/dev/goodix_fp`: Goodix SPI fingerprint control device. The live device
  reports `0666 system:system`. The 5.4 trace observes ioctl values
  `0x80016700`, `0x6702`–`0x6707`, and `0x40046705`; meanings/counts are in
  `ioctl-inventory.md`.
- `/dev/qseecom`: Qualcomm TEE device; live mode `0660 system:drmrpc`.
- `/dev/adsprpc-smd`: CDSP FastRPC device; live mode `0664 system:system`.
- `/dev/adsprpc-smd-secure`: live mode `0644 system:system`.
- Input event device named `goodix_ts`, reporting `EV_KEY` code `0x152` for
  FOD finger down/up.
- `/sys/touchpanel/fod_status`: touch FOD gate; live mode `0644 system:system`.
- `/sys/devices/platform/soc/soc:qcom,dsi-display-primary/fod_ui` is readable
  (`0444`); `fod_hbm` is write-only (`0220`). The HAL receives UI readiness
  through its extension command; the display kernel path handles HBM.
- `/sys/class/drm/card0-DSI-1/disp_param` is referenced by a helper in the
  HAL but was absent on the captured boot. This helper is not used by the
  normal Raphael FOD path in the existing trace/spec.
- QSEE secure app directory `/vendor/firmware_mnt/image`, TA name `gfraph`;
  TA itself remains proprietary.

Device permission rules are in
`dt_sources/android_device_xiaomi_sm8150-common/rootdir/etc/init.xiaomi.rc`,
`init.target.rc`, and `ueventd.qcom.rc`. The Goodix 5.4 implementation source
was not found in the checked-in kernel trees, so ioctl semantics are
trace-backed rather than source-verified here.
