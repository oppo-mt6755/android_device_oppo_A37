#include <new>
#include <ui/GraphicBuffer.h>

namespace {
constexpr size_t kLegacyGraphicBufferSize = 160;
static_assert(sizeof(android::GraphicBuffer) >= kLegacyGraphicBufferSize);

size_t bufferAllocationSize(size_t size) {
    return size == kLegacyGraphicBufferSize ? sizeof(android::GraphicBuffer) : size;
}
}  // namespace

// Only the legacy libraries with audited 160-byte GraphicBuffer allocations
// import these symbols. The ordinary C++ allocator remains available elsewhere.
extern "C" void* legacy_camera_operator_new(size_t size) {
    return ::operator new(bufferAllocationSize(size));
}

extern "C" void* legacy_camera_operator_new_nothrow(size_t size, const std::nothrow_t& tag) {
    return ::operator new(bufferAllocationSize(size), tag);
}
