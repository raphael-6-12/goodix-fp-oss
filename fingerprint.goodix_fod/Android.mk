LOCAL_PATH := $(call my-dir)

include $(CLEAR_VARS)
LOCAL_MODULE := fingerprint.goodix_fod.default
LOCAL_MODULE_TAGS := optional
LOCAL_SRC_FILES := src/fingerprint_hal.cpp
LOCAL_CPPFLAGS := -std=c++17 -fvisibility=hidden -fno-exceptions -fno-rtti
LOCAL_C_INCLUDES := $(LOCAL_PATH)/include
VENDOR_LIB64 ?= $(LOCAL_PATH)/../../work/blobs/vendor/lib64
SYSTEM_LIB64 ?= $(LOCAL_PATH)/../../work/blobs/system/lib64
GOODIX_LIBGF_DIR ?= $(LOCAL_PATH)/../../goodix-fod-oss/system/vendor/lib64
ifeq ($(wildcard $(GOODIX_LIBGF_DIR)/libgf_hal.so),)
$(error Missing OSS libgf_hal.so in GOODIX_LIBGF_DIR=$(GOODIX_LIBGF_DIR); refusing to link the proprietary vendor copy)
endif
LOCAL_MODULE_FILENAME := fingerprint.goodix_fod.default
LOCAL_LDFLAGS := -L$(GOODIX_LIBGF_DIR) -L$(VENDOR_LIB64) -L$(SYSTEM_LIB64) -Wl,--no-as-needed -Wl,-soname,fingerprint.goodix_fod.default.so
LOCAL_LDLIBS := -l:libc++.so -l:libbase.so -l:libhidlbase.so -l:libvndksupport.so -l:libhwbinder.so -l:libhidltransport.so -l:libbinder.so -l:libutils.so -l:libcutils.so -l:liblog.so -l:libhardware.so -l:libgf_hal.so -lc -lm -ldl
include $(BUILD_SHARED_LIBRARY)
