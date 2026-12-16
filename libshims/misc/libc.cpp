/*
 * Copyright (C) 2017 The LineageOS Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include <pthread.h>
#include <stdint.h>
#include <stdlib.h>

extern "C" {
    pid_t __pthread_gettid(pthread_t t) {
        return pthread_gettid_np(t);
    }
}

extern "C" void android_memset16(uint16_t* destination, uint16_t value, size_t bytes) {
    for (size_t index = 0; index < bytes / sizeof(value); ++index) {
        destination[index] = value;
    }
}

// The RIL expects JNI modified UTF-8, including two bytes for a zero code unit.
extern "C" size_t strnlen16to8(const char16_t* source, size_t length) {
    size_t bytes = 0;
    for (size_t index = 0; index < length; ++index) {
        const char16_t unit = source[index];
        const size_t width = unit > 0x7ff ? 3 : (unit == 0 || unit > 0x7f ? 2 : 1);
        if (bytes >= SIZE_MAX - width) return SIZE_MAX - 1;
        bytes += width;
    }
    return bytes;
}

extern "C" char* strncpy16to8(char* destination, const char16_t* source, size_t length) {
    char* output = destination;
    for (size_t index = 0; index < length; ++index) {
        const char16_t unit = source[index];
        if (unit > 0x7ff) {
            *output++ = (unit >> 12) | 0xe0;
            *output++ = ((unit >> 6) & 0x3f) | 0x80;
            *output++ = (unit & 0x3f) | 0x80;
        } else if (unit == 0 || unit > 0x7f) {
            *output++ = (unit >> 6) | 0xc0;
            *output++ = (unit & 0x3f) | 0x80;
        } else {
            *output++ = unit;
        }
    }
    *output = '\0';
    return destination;
}

extern "C" char* strndup16to8(const char16_t* source, size_t length) {
    if (source == nullptr) return nullptr;
    const size_t bytes = strnlen16to8(source, length);
    if (bytes >= SIZE_MAX - 1) return nullptr;
    char* destination = static_cast<char*>(malloc(bytes + 1));
    if (destination == nullptr) return nullptr;
    return strncpy16to8(destination, source, length);
}
