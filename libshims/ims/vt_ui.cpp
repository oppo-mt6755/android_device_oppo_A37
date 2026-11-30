/*
 * Copyright (C) 2026 The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */

#include <new>
#include <ui/GraphicBuffer.h>

extern "C" void* _ZN7android13GraphicBufferC1EP19ANativeWindowBufferb(
        void* self, ANativeWindowBuffer* buffer, bool keepOwnership) {
    return new (self) android::GraphicBuffer(buffer->width, buffer->height,
            buffer->format, 1, static_cast<uint32_t>(buffer->usage_deprecated),
            buffer->stride, const_cast<native_handle_t*>(buffer->handle), keepOwnership);
}

extern "C" android::status_t _ZN7android13GraphicBuffer4lockEjPPv(
        android::GraphicBuffer *self, uint32_t usage, void **address) {
    return self->lock(usage, address);
}

// The legacy VT library reserves this entry point for video calls.
// Voice IMS does not use the incompatible camera client interface.
extern "C" android::status_t _ZN7android6Camera13connectLegacyEiiRKNS_8String16EiRNS_2spIS0_EE(
        int, int, const void*, int, void*) {
    return android::INVALID_OPERATION;
}

extern "C" android::status_t legacy_vt_camera_info(int, void*)
        __asm__("_ZN7android10CameraBaseINS_6CameraENS_12CameraTraitsIS1_EEE13getCameraInfoEiPNS_8hardware10CameraInfoE");

extern "C" android::status_t legacy_vt_camera_info(int, void*) {
    return android::INVALID_OPERATION;
}
