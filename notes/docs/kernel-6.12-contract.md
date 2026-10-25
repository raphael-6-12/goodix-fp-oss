# Kernel 6.12 fingerprint contract

The live runtime evidence is from Raphael 5.4. The 5.4 sensor driver exposes
`/dev/goodix_fp` with ioctl values listed in `ioctl-inventory.md`. A 6.12
driver source exists at `kernel-6.12/drivers/input/misc/goodix_fp.c`; this
document does not yet establish the complete semantic/permission match or
runtime behavior on 6.12. Do not claim 6.12 compatibility until that source
and its DT/ueventd rules are audited and exercised on-device.
