#include <utils/Errors.h>
#include <utils/String8.h>

namespace android {

class AudioSystem {
public:
    static String8 getParameters(int ioHandle, const String8& keys);
    static status_t setParameters(int ioHandle, const String8& values);
};

// The legacy XML parser checks NVRAM first. An empty response to the
// engineering-tool query leaves it using the packaged tuning files.
String8 AudioSystem::getParameters(int, const String8&) {
    return String8();
}

// Live tuning requires the stock engineering service.
status_t AudioSystem::setParameters(int, const String8&) {
    return INVALID_OPERATION;
}

}  // namespace android
