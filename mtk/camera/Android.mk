HAL3ON1_PATH := $(call my-dir)

include $(CLEAR_VARS)

LOCAL_PATH := $(HAL3ON1_PATH)
LOCAL_C_INCLUDES := \
    $(DEVICE_PATH)/mtk/graphics/gralloc_extra/include \
    system/media/camera/include \
    frameworks/native/include \
    external/libyuv/files/include

LOCAL_SRC_FILES := \
    HAL3on1-adapter.cpp

LOCAL_SHARED_LIBRARIES := \
    libgralloc_extra \
    libhardware \
    liblog \
    libutils \
    libcutils \
    libbase \
    libhidltransport \
    libcamera_metadata \
    libgui_vendor \
    libui \
    android.hardware.camera.device@3.3 \
    android.hidl.token@1.0-utils \
    android.hardware.graphics.bufferqueue@1.0 \
    libbinder \
    libjpeg

LOCAL_STATIC_LIBRARIES := \
    android.hardware.camera.common-helper \
    libarect \
    libyuv_static

LOCAL_CPPFLAGS += -DLOG_NDEBUG=1 -Wno-unused-parameter -Wno-unused-variable

ifneq ($(TARGET_SYSFS_FLASH_PATH_BRIGHTNESS),)
    LOCAL_CFLAGS += -DSYSFS_FLASH_PATH_BRIGHTNESS=\"$(TARGET_SYSFS_FLASH_PATH_BRIGHTNESS)\"
endif

ifneq ($(TARGET_SYSFS_FLASH_PATH_BRIGHTNESS_FALLBACK),)
    LOCAL_CFLAGS += -DSYSFS_FLASH_PATH_BRIGHTNESS_FALLBACK=\"$(TARGET_SYSFS_FLASH_PATH_BRIGHTNESS_FALLBACK)\"
endif

LOCAL_HEADER_LIBRARIES := libnativebase_headers
LOCAL_MODULE_RELATIVE_PATH := hw
LOCAL_MODULE := camera.$(TARGET_BOARD_PLATFORM)
LOCAL_MODULE_TAGS := optional
LOCAL_MULTILIB := 32
LOCAL_CFLAGS += -DSYSFS_FLASH_PATH_BRIGHTNESS=\"/sys/class/leds/torch/brightness\" \
                -DSYSFS_FLASH_PATH_BRIGHTNESS_FALLBACK=\"/sys/class/leds/flashlight/brightness\"
LOCAL_PROPRIETARY_MODULE := true

include $(BUILD_SHARED_LIBRARY)
