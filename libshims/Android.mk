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
LOCAL_SRC_FILES := misc/libc.cpp misc/strdup8to16.c
LOCAL_SHARED_LIBRARIES := libc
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

# Keep the stock Mali driver's Region objects in the legacy Vector layout.
include $(CLEAR_VARS)
LOCAL_MODULE := libshim_region
LOCAL_SRC_FILES := ui/region.cpp
LOCAL_SHARED_LIBRARIES := libui libutils
LOCAL_MULTILIB := both
LOCAL_PROPRIETARY_MODULE := true
include $(BUILD_SHARED_LIBRARY)

# Legacy multimedia imports forward to the current platform graphics implementation.
include $(CLEAR_VARS)
LOCAL_MODULE := mtkui
LOCAL_SRC_FILES := ui/libui.cpp ui/atomic.c
LOCAL_SHARED_LIBRARIES := libui libgui libsensor libbinder mtklog
LOCAL_HEADER_LIBRARIES := libcutils_headers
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
LOCAL_SRC_FILES := ims/vt_media.c ims/vt_skia.c ims/vt_stagefright.cpp ims/vt_ui.cpp
LOCAL_C_INCLUDES := frameworks/av/media/libstagefright/include
LOCAL_SHARED_LIBRARIES := liblog libui libutils libstagefright libstagefright_foundation
LOCAL_PROPRIETARY_MODULE := true
LOCAL_MULTILIB := 32
include $(BUILD_SHARED_LIBRARY)

include $(CLEAR_VARS)
LOCAL_MODULE := libmtk_ims_sockets
LOCAL_SRC_FILES := ims/sockets.c
LOCAL_SHARED_LIBRARIES := libc
LOCAL_PROPRIETARY_MODULE := true
LOCAL_MULTILIB := 32
include $(BUILD_SHARED_LIBRARY)
