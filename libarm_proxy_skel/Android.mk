LOCAL_PATH := $(call my-dir)
GOODIX_HVX_LIB_DIR ?= $(LOCAL_PATH)/../../work/oss-libs/arm64-v8a

include $(CLEAR_VARS)
LOCAL_MODULE := arm_proxy_skel
LOCAL_SRC_FILES := src/arm_proxy_skel.c
LOCAL_CFLAGS := -std=c11 -Wall -Wextra -Werror -fvisibility=hidden
LOCAL_LDFLAGS := -nostartfiles -Wl,--no-as-needed -Wl,-Bsymbolic -Wl,--hash-style=sysv -Wl,--defsym=__bss_start__=__bss_start -Wl,--defsym=__bss_end__=_end -Wl,--defsym=_bss_end__=_end -Wl,--defsym=__end__=_end -L$(GOODIX_HVX_LIB_DIR)
LOCAL_LDLIBS := -llog -ldl -lhvx_proxy_stub -lm -lc
include $(BUILD_SHARED_LIBRARY)
