LOCAL_PATH := $(call my-dir)

# Optional performance hints from the stock camera stack.
include $(CLEAR_VARS)
LOCAL_MODULE := libshim_perf
LOCAL_SRC_FILES := misc/perf.c
LOCAL_MULTILIB := both
LOCAL_PROPRIETARY_MODULE := true
include $(BUILD_SHARED_LIBRARY)

# Miscellaneous legacy C imports, following the Hermes libshims layout.
include $(CLEAR_VARS)
LOCAL_MODULE := mtkc
LOCAL_SRC_FILES := misc/libc.cpp misc/strdup16to8.c misc/strdup8to16.c audio/headset.cpp
LOCAL_SHARED_LIBRARIES := libc
LOCAL_PROPRIETARY_MODULE := true
include $(BUILD_SHARED_LIBRARY)

include $(CLEAR_VARS)
LOCAL_MODULE := libshim_audio_params
LOCAL_SRC_FILES := audio/parameters.cpp
LOCAL_SHARED_LIBRARIES := libutils libxml2
LOCAL_MULTILIB := both
LOCAL_PROPRIETARY_MODULE := true
include $(BUILD_SHARED_LIBRARY)

# Binder instance method used by the legacy PQ service.
include $(CLEAR_VARS)
LOCAL_MODULE := libshim_binder
LOCAL_SRC_FILES := misc/binder.cpp
LOCAL_SHARED_LIBRARIES := libbinder libutils
LOCAL_MULTILIB := both
LOCAL_PROPRIETARY_MODULE := true
include $(BUILD_SHARED_LIBRARY)

include $(CLEAR_VARS)
LOCAL_MODULE := mtklog
LOCAL_SRC_FILES := misc/liblog.c
LOCAL_SHARED_LIBRARIES := liblog
LOCAL_PROPRIETARY_MODULE := true
include $(BUILD_SHARED_LIBRARY)

include $(CLEAR_VARS)
LOCAL_MODULE := libshim_atomic
LOCAL_SRC_FILES := misc/atomic.c
LOCAL_MULTILIB := both
LOCAL_PROPRIETARY_MODULE := true
include $(BUILD_SHARED_LIBRARY)

include $(CLEAR_VARS)
LOCAL_MODULE := libshim_region
LOCAL_SRC_FILES := ui/region.cpp
LOCAL_SHARED_LIBRARIES := libui libutils
LOCAL_MULTILIB := both
LOCAL_PROPRIETARY_MODULE := true
include $(BUILD_SHARED_LIBRARY)

# Camera imports forward to the current platform graphics implementation.
include $(CLEAR_VARS)
LOCAL_MODULE := mtkui
LOCAL_SRC_FILES := ui/libui.cpp ui/atomic.c ui/property_map.cpp ui/surface_mapper.cpp ui/camera_paths.cpp
LOCAL_SHARED_LIBRARIES := libui libgui liblog libutils mtklog
LOCAL_MULTILIB := 32
LOCAL_PROPRIETARY_MODULE := true
include $(BUILD_SHARED_LIBRARY)

include $(CLEAR_VARS)
LOCAL_MODULE := libshim_graphic_buffer
LOCAL_SRC_FILES := ui/graphic_buffer_alloc.cpp
LOCAL_SHARED_LIBRARIES := libui
LOCAL_MULTILIB := 32
LOCAL_PROPRIETARY_MODULE := true
include $(BUILD_SHARED_LIBRARY)

include $(CLEAR_VARS)
LOCAL_MODULE := libshim_jpeg
LOCAL_SRC_FILES := jpeg/jpeg.c
LOCAL_SHARED_LIBRARIES := libmtkjpeg
LOCAL_MULTILIB := 32
LOCAL_PROPRIETARY_MODULE := true
include $(BUILD_SHARED_LIBRARY)

# Native IMS imports remain scoped to their individual vendor consumers.
include $(CLEAR_VARS)
LOCAL_MODULE := libmtk_ims_bionic
LOCAL_SRC_FILES := ims/bionic.cpp
LOCAL_SHARED_LIBRARIES := libc
LOCAL_PROPRIETARY_MODULE := true
include $(BUILD_SHARED_LIBRARY)

include $(CLEAR_VARS)
LOCAL_MODULE := libmtk_ims_ifc
LOCAL_SRC_FILES := ims/ifc_ccmni.c
LOCAL_SHARED_LIBRARIES := libc
LOCAL_PROPRIETARY_MODULE := true
include $(BUILD_SHARED_LIBRARY)

include $(CLEAR_VARS)
LOCAL_MODULE := libshim_ims_vt
LOCAL_SRC_FILES := ims/vt_audio.cpp ims/vt_media.c ims/vt_skia.c ims/vt_stagefright.cpp ims/vt_ui.cpp
LOCAL_C_INCLUDES := frameworks/av/media/libstagefright/include
LOCAL_SHARED_LIBRARIES := libaudioclient liblog libui libutils libstagefright libstagefright_foundation
# NuMediaExtractor is a platform-only class on Android 16.
LOCAL_SYSTEM_EXT_MODULE := true
LOCAL_MULTILIB := 32
include $(BUILD_SHARED_LIBRARY)

include $(CLEAR_VARS)
LOCAL_MODULE := libmtk_ims_sockets
LOCAL_SRC_FILES := ims/sockets.c
LOCAL_SHARED_LIBRARIES := libc
LOCAL_PROPRIETARY_MODULE := true
LOCAL_MULTILIB := 32
include $(BUILD_SHARED_LIBRARY)

include $(CLEAR_VARS)
LOCAL_MODULE := libmtk_ims_netd
LOCAL_SRC_FILES := ims/netd.c
LOCAL_SHARED_LIBRARIES := libandroid_net
LOCAL_PROPRIETARY_MODULE := true
LOCAL_MULTILIB := 32
include $(BUILD_SHARED_LIBRARY)
