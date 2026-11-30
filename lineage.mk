$(call inherit-product, $(SRC_TARGET_DIR)/product/core_64_bit.mk)
$(call inherit-product, $(SRC_TARGET_DIR)/product/go_defaults_common.mk)
$(call inherit-product, $(SRC_TARGET_DIR)/product/full_base_telephony.mk)
$(call inherit-product, device/oppo/A37/device.mk)
$(call inherit-product, vendor/lineage/config/common_mini_go_phone.mk)

DEVICE_PACKAGE_OVERLAYS += device/oppo/A37/overlay-lineage

PRODUCT_DEVICE := A37
PRODUCT_NAME := lineage_A37
PRODUCT_BRAND := OPPO
PRODUCT_MODEL := A37m
PRODUCT_MANUFACTURER := OPPO
PRODUCT_RELEASE_NAME := A37
PRODUCT_RESTRICT_VENDOR_FILES := false

PRODUCT_SHIPPING_API_LEVEL := 22
PRODUCT_USE_DYNAMIC_PARTITIONS := false

# The 3.10 kernel lacks userfaultfd and MREMAP_DONTUNMAP.
PRODUCT_ENABLE_UFFD_GC := false

# Mount factory APEX payloads directly from the system image.
PRODUCT_COMPRESSED_APEX := false

# The legacy 3.10 kernel uses cgroups v1 and has no system/app cgroup hierarchy.
PRODUCT_CGROUP_V2_SYS_APP_ISOLATION_ENABLED := false

# Android Go
PRODUCT_PACKAGES += SystemUIGo
PRODUCT_DEX_PREOPT_GENERATE_DM_FILES := true
DONT_UNCOMPRESS_PRIV_APPS_DEXS := true

# The legacy kernel has no per-app memory controller.
PRODUCT_VENDOR_PROPERTIES += ro.config.per_app_memcg=false

# Bound ART work on startup and keep background compilation off the second cluster.
PRODUCT_SYSTEM_PROPERTIES += \
    dalvik.vm.boot-dex2oat-threads=2 \
    dalvik.vm.dex2oat-threads=2 \
    dalvik.vm.background-dex2oat-cpu-set=0,1,2,3 \
    dalvik.vm.systemservercompilerfilter=speed-profile \
    pm.dexopt.first-boot.concurrency=1 \
    pm.dexopt.boot-after-ota.concurrency=1 \
    pm.dexopt.boot-after-mainline-update.concurrency=1

# Leave app compilation to ART to fit the factory system partition.
$(call add-product-dex-preopt-module-config,Launcher3QuickStepGo SystemUIGo,disable)
