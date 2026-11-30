#include <new>
#include <gui/Surface.h>
#include <ui/GraphicBufferMapper.h>

// Both legacy effect HAL allocation sites reserve 0x6f8 bytes for Surface.
static_assert(sizeof(android::Surface) <= 0x6f8);
extern "C" void legacy_surface(android::Surface*, const android::sp<android::IGraphicBufferProducer>&,
        bool) __asm__("_ZN7android7SurfaceC1ERKNS_2spINS_22IGraphicBufferProducerEEEb");
extern "C" void legacy_surface(android::Surface* self,
        const android::sp<android::IGraphicBufferProducer>& producer, bool controlledByApp) {
    new (self) android::Surface(producer, controlledByApp);
}

extern "C" int legacy_mapper_unlock(android::GraphicBufferMapper*, buffer_handle_t)
        __asm__("_ZN7android19GraphicBufferMapper6unlockEPK13native_handle");
extern "C" int legacy_mapper_unlock(android::GraphicBufferMapper* self, buffer_handle_t handle) {
    return self->unlock(handle);
}
