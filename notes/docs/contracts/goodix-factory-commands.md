# Goodix factory command contract

The stock dump at `/home/nato66613/xiaomi_raphael_dump` contains the Goodix SZ factory app (`com.goodix.fingerprint.setting`, version 1.0.400.2008211747). Its framework wrapper exposes `testCmd(int, byte[])`; the HIDL backend forwards this as `IGoodixFingerprintDaemon::sendCommand(int32_t, vec<uint8_t>, callback)`. This is a real client of the Goodix extension path and means factory/product-test support is part of the compatibility surface.

The command IDs below are the app-declared Shenzhen test commands. They establish command names and numeric IDs only. The byte-vector layouts and response contracts still require independent confirmation. Do not infer that any command is safe to issue to the live sensor. Decompiled APK material remains under `decompiled/goodix_sz_apk/`; only these names, IDs, and interface facts are recorded here.

## Static dispatch facts from the live arm64 library

Ghidra analysis of the live arm64 `SZCustomizedProductTest::executeCommand`
and `HalContext::onExtModuleCommand` establishes these command families. The
32-bit stock build was also analyzed as a cross-check, but is not used as an
arm64 ABI source:

| IDs | Observed dispatch | Unknowns |
|---|---|---|
| `0x600`, `0x601` | Post finger-down/up events to EventCenter and call sensor/display virtual methods. | Exact input vector and callback effects. |
| `0x614`–`0x61b`, `0x664`–`0x665`, `0x696`–`0x697` | Factory capture/image or calibration paths. | Payload structures, outputs, and full command coverage. |
| `0x61d`, `0x61e` | Start/stop exposure auto-calibration. Command `0x61d` reads two little-endian `u32` values: magic `0x14b4` at offset 0 and brightness at offset 4; absent/mismatched magic selects zero. | Worker completion callback and units/range of brightness. |
| `0x61f`, `0x620` | Reset-related sensor path, event-handler registration and sensor lifecycle calls. | Distinct command semantics and reset result payload. |
| `0x621`, `0x625` | SPI test and factory MT check. | Input/output layouts. |
| `0x63d` | Writes `0x20000` to `/sys/class/drm/card0-DSI-1/disp_param`; waits 50 ms and reports test-command completion. Write failure result is `0x8b`. | Exact response callback fields and display side effects. |
| `0x63e` | Writes `0xF0000` to `/sys/class/drm/card0-DSI-1/disp_param`; waits 50 ms and reports test-command completion. Write failure result is `0x8c`. | Exact response callback fields and display side effects. |
| `0x63f`, `0x640` | Write `1023` / `600` to `/sys/class/backlight/panel0-backlight/brightness`; wait 50 ms and report completion. Failure results are `0x8d` / `0x8e`. | Exact response callback fields and display side effects. |
| `0x642` | MT information query (recognized by library, not listed in the app constants). | Output layout. |
| Other commands | Delegated to `SZProductTest::executeCommand`. | Full dispatch map and all wire layouts. |

`HalContext::onExtModuleCommand` iterates registered extension modules. Return
`0x430` means “not handled”; zero ends dispatch successfully; another status
ends dispatch with that error. This behavior matches in both the live arm64
capture and the 32-bit stock reference.

| App command | ID |
|---|---:|
| `CMD_TEST_SZ_CANCEL` | `0x60c` |
| `CMD_TEST_SZ_CANCEL_FRR_FAR` | `0x634` |
| `CMD_TEST_SZ_CANCEL_FRR_FAR_PREPROCESS` | `0x637` |
| `CMD_TEST_SZ_CLOSE_HBM_MODE` | `0x63e` |
| `CMD_TEST_SZ_DELETE_UNTRUSTED_ENROLLED_FINGER` | `0x607` |
| `CMD_TEST_SZ_DUMP_TEMPLATE` | `0x63c` |
| `CMD_TEST_SZ_ENROLL` | `0x602` |
| `CMD_TEST_SZ_ENROLL_TEMPLATE_COUNT` | `0x60a` |
| `CMD_TEST_SZ_FIND_SENSOR` | `0x603` |
| `CMD_TEST_SZ_FINGER_DOWN` | `0x600` |
| `CMD_TEST_SZ_FINGER_UP` | `0x601` |
| `CMD_TEST_SZ_FRR_FAR_DEL_FINGER` | `0x633` |
| `CMD_TEST_SZ_FRR_FAR_ENROLL_FINISH` | `0x631` |
| `CMD_TEST_SZ_FRR_FAR_GET_CHIP_TYPE` | `0x628` |
| `CMD_TEST_SZ_FRR_FAR_INIT` | `0x629` |
| `CMD_TEST_SZ_FRR_FAR_PLAY_AUTHENTICATE` | `0x630` |
| `CMD_TEST_SZ_FRR_FAR_PLAY_AUTH_RAWDATA` | `0x636` |
| `CMD_TEST_SZ_FRR_FAR_PLAY_CALIBRATION` | `0x62e` |
| `CMD_TEST_SZ_FRR_FAR_PLAY_ENROLL` | `0x62f` |
| `CMD_TEST_SZ_FRR_FAR_PLAY_ENROLL_RAWDATA` | `0x635` |
| `CMD_TEST_SZ_FRR_FAR_RECORD_AUTHENTICATE` | `0x62c` |
| `CMD_TEST_SZ_FRR_FAR_RECORD_AUTHENTICATE_FINISH` | `0x62d` |
| `CMD_TEST_SZ_FRR_FAR_RECORD_CALIBRATION` | `0x62a` |
| `CMD_TEST_SZ_FRR_FAR_RECORD_ENROLL` | `0x62b` |
| `CMD_TEST_SZ_FRR_FAR_SAVE_FINGER` | `0x632` |
| `CMD_TEST_SZ_FT_CALIBRATE` | `0x624` |
| `CMD_TEST_SZ_FT_CAPTURE_CHART` | `0x619` |
| `CMD_TEST_SZ_FT_CAPTURE_CHART_CAPTURE` | `0x665` |
| `CMD_TEST_SZ_FT_CAPTURE_CHECKBOX` | `0x61a` |
| `CMD_TEST_SZ_FT_CAPTURE_CHECKBOX_CAPTURE` | `0x664` |
| `CMD_TEST_SZ_FT_CAPTURE_CHECKBOX_PERFORMANCE` | `0x6c8` |
| `CMD_TEST_SZ_FT_CAPTURE_DARK_BASE` | `0x614` |
| `CMD_TEST_SZ_FT_CAPTURE_H_DARK` | `0x615` |
| `CMD_TEST_SZ_FT_CAPTURE_H_FLESH` | `0x617` |
| `CMD_TEST_SZ_FT_CAPTURE_LOCATION_IMAGE` | `0x61b` |
| `CMD_TEST_SZ_FT_CAPTURE_L_DARK` | `0x616` |
| `CMD_TEST_SZ_FT_CAPTURE_L_FLESH` | `0x618` |
| `CMD_TEST_SZ_FT_CAPTURE_SIMPLE_CALI` | `0x697` |
| `CMD_TEST_SZ_FT_CAPTURE_SIMPLE_CHART` | `0x696` |
| `CMD_TEST_SZ_FT_EXIT` | `0x623` |
| `CMD_TEST_SZ_FT_EXPO_AUTO_CALIBRATION` | `0x61d` |
| `CMD_TEST_SZ_FT_FACTORY_PERFORMANCE` | `0x61c` |
| `CMD_TEST_SZ_FT_INIT` | `0x622` |
| `CMD_TEST_SZ_FT_MT_CHECK` | `0x625` |
| `CMD_TEST_SZ_FT_RESET` | `0x61f` |
| `CMD_TEST_SZ_FT_SPI` | `0x621` |
| `CMD_TEST_SZ_FT_SPI_RST_INT` | `0x620` |
| `CMD_TEST_SZ_FT_STOP_EXPO_AUTO_CALIBRATION` | `0x61e` |
| `CMD_TEST_SZ_FUSION_PREVIEW` | `0x604` |
| `CMD_TEST_SZ_GET_CONFIG` | `0x60d` |
| `CMD_TEST_SZ_GET_VERSION` | `0x60e` |
| `CMD_TEST_SZ_K_B_CALIBRATION` | `0x60f` |
| `CMD_TEST_SZ_LDC_CALIBRATE` | `0x609` |
| `CMD_TEST_SZ_RAWDATA_PREVIEW` | `0x608` |
| `CMD_TEST_SZ_SET_DUMP_ENABLE_FLAG` | `0x641` |
| `CMD_TEST_SZ_SET_GROUP_ID` | `0x610` |
| `CMD_TEST_SZ_SET_HBM_MODE` | `0x63d` |
| `CMD_TEST_SZ_SET_HIGH_BRIGHTNESS` | `0x63f` |
| `CMD_TEST_SZ_SET_LOW_BRIGHTNESS` | `0x640` |
| `CMD_TEST_SZ_TEST_BASE` | `0x600` |
| `CMD_TEST_SZ_UNTRUSTED_AUTHENTICATE` | `0x606` |
| `CMD_TEST_SZ_UNTRUSTED_ENROLL` | `0x605` |
| `CMD_TEST_SZ_UNTRUSTED_ENUMERATE` | `0x613` |
| `CMD_TEST_SZ_UPDATE_CAPTURE_PARM` | `0x60b` |
| `CMD_TEST_SZ_UPDATE_CFG` | `0x611` |
| `CMD_TEST_SZ_UPDATE_FW` | `0x612` |
