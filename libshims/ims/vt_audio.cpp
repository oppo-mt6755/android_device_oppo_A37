/*
 * Copyright (C) 2026 The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */

#include <cstddef>
#include <cstdint>
#include <new>
#include <utility>
#include <media/ToneGenerator.h>

namespace {

// The 32-bit VT library allocates 100 bytes and inlines isInited() as a
// 16-bit state read at offset 24. The platform object's layout has changed.
struct LegacyToneGenerator {
    android::sp<android::ToneGenerator> generator;
    uint8_t reserved[20];
    uint16_t initialized;
};

static_assert(offsetof(LegacyToneGenerator, initialized) == 24);
static_assert(sizeof(LegacyToneGenerator) <= 100);

}  // namespace

extern "C" void legacy_vt_tone_create(LegacyToneGenerator* storage,
        audio_stream_type_t stream, float volume, bool canCallJava) {
    auto generator = android::sp<android::ToneGenerator>::make(stream, volume, canCallJava);
    const uint16_t initialized = generator->isInited();
    new (storage) LegacyToneGenerator{std::move(generator), {}, initialized};
}

extern "C" void legacy_vt_tone_destroy(LegacyToneGenerator* storage) {
    storage->~LegacyToneGenerator();
}

extern "C" bool legacy_vt_tone_start(LegacyToneGenerator* storage, int tone, int durationMs) {
    return storage->generator->startTone(
            static_cast<android::ToneGenerator::tone_type>(tone), durationMs);
}

extern "C" void legacy_vt_tone_stop(LegacyToneGenerator* storage) {
    storage->generator->stopTone();
}
