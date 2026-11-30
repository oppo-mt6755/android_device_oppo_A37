// SPDX-License-Identifier: Apache-2.0

#include <cstring>
#include <utils/String8.h>

using android::String8;

String8 legacy_get_base_path(const String8* path)
        __asm__("_ZNK7android7String811getBasePathEv");

String8 legacy_get_base_path(const String8* path) {
    const char* start = path->c_str();
    const char* separator = std::strrchr(start, '/');
    const char* extension = std::strrchr(separator ? separator + 1 : start, '.');
    return extension ? String8(start, extension - start) : *path;
}

void legacy_set_path_name(String8* path, const char* name)
        __asm__("_ZN7android7String811setPathNameEPKc");

void legacy_set_path_name(String8* path, const char* name) {
    size_t length = std::strlen(name);
    if (length && name[length - 1] == '/') {
        --length;
    }
    path->setTo(name, length);
}
