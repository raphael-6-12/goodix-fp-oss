LOCAL_PATH := $(call my-dir)
GOODIX_CDSPRPC_LIB_DIR ?= $(LOCAL_PATH)/../../work/hvx-link-stubs/arm64-v8a

include $(CLEAR_VARS)
LOCAL_MODULE := hvx_proxy_stub
LOCAL_SRC_FILES := src/hvx_proxy_stub.c src/proxy_metadata.S
LOCAL_CFLAGS := -std=c11 -Wall -Wextra -Werror -fvisibility=hidden -fno-stack-protector
LOCAL_LDFLAGS := -nostartfiles -Wl,-Bsymbolic -Wl,-z,noexecstack -Wl,--hash-style=sysv -Wl,--no-as-needed -Wl,--defsym=__bss_start__=__bss_start -Wl,--defsym=__bss_end__=_end -Wl,--defsym=_bss_end__=_end -Wl,--defsym=__end__=_end -Wl,--defsym=_edata=__bss_start -L$(GOODIX_CDSPRPC_LIB_DIR)
LOCAL_LDLIBS := -llog -ldl -lcdsprpc -lm -lc
include $(BUILD_SHARED_LIBRARY)
