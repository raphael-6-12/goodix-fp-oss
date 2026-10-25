LOCAL_PATH := $(call my-dir)

include $(CLEAR_VARS)
LOCAL_MODULE := gf_hal
LOCAL_MODULE_FILENAME := libgf_hal
LOCAL_SRC_FILES := \
    src/gf_error.cpp \
    src/event_center.cpp \
    src/device.cpp \
    src/ca_entry.cpp \
    src/hal_dsp.cpp \
    src/fingerprint_core.cpp \
    src/hal_context.cpp \
    src/service.cpp \
    src/symbols_export.S

LOCAL_CPPFLAGS := -std=c++17 -fvisibility=default -fno-exceptions -fno-rtti
LOCAL_CFLAGS := -fvisibility=default
LOCAL_ASMFLAGS := -fvisibility=default
LOCAL_C_INCLUDES := $(LOCAL_PATH)/include

VENDOR_LIB64 ?= $(LOCAL_PATH)/../../work/blobs/vendor/lib64
SYSTEM_LIB64 ?= $(LOCAL_PATH)/../../work/blobs/system/lib64

LOCAL_LDFLAGS := -L$(VENDOR_LIB64) -L$(SYSTEM_LIB64) \
    -Wl,-soname,libgf_hal.so \
    -Wl,-z,now \
    -Wl,-z,noexecstack \
    -Wl,--no-as-needed \
    -Wl,--hash-style=gnu \
    -Wl,--version-script,$(LOCAL_PATH)/libgf_hal.map

LOCAL_LDLIBS := \
    -l:libhidlbase.so \
    -l:libhwbinder.so \
    -l:libhidltransport.so \
    -l:libbinder.so \
    -l:libutils.so \
    -l:libcutils.so \
    -l:liblog.so \
    -l:libhardware.so \
    -l:libion.so \
    -l:libQSEEComAPI.so \
    -l:vendor.goodix.hardware.biometrics.fingerprint@2.1.so \
    -lc -lm -ldl -l:libc++.so

include $(BUILD_SHARED_LIBRARY)
