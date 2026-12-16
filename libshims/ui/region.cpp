/*
 * SPDX-License-Identifier: Apache-2.0
 */

#include <new>
#include <ui/Region.h>
#include <utils/Vector.h>

using android::Rect;
using android::Region;

struct LegacyRegion {
    // The Mali driver reads the old Region's Vector storage and size directly.
    android::Vector<Rect> rects;

    void set(const Rect& rect) {
        rects.clear();
        rects.add(rect);
    }

    size_t count() const {
        return rects.size() > 1 ? rects.size() - 1 : rects.size();
    }

    Region toRegion() const {
        Region region;
        for (size_t i = 0; i < count(); ++i) {
            region.orSelf(rects[i]);
        }
        return region;
    }

    void assign(const Region& region) {
        rects.clear();
        rects.appendArray(region.begin(), region.end() - region.begin());
        if (!region.isRect()) {
            rects.add(region.getBounds());
        }
    }
};

extern "C" {

void legacy_region_init(LegacyRegion* self) {
    new (self) LegacyRegion;
    self->set(Rect(0, 0));
}

void legacy_region_destroy(LegacyRegion* self) {
    self->~LegacyRegion();
}

void legacy_region_set(LegacyRegion* self, uint32_t width, uint32_t height) {
    self->set(Rect(width, height));
}

void legacy_region_clear(LegacyRegion* self) {
    self->set(Rect(0, 0));
}

const Rect* legacy_region_get_array(const LegacyRegion* self, size_t* count) {
    if (count != nullptr) {
        *count = self->count();
    }
    return self->rects.array();
}

LegacyRegion* legacy_region_union(LegacyRegion* self, const Rect& rect) {
    Region region = self->toRegion();
    self->assign(region.orSelf(rect));
    return self;
}

LegacyRegion* legacy_region_subtract(LegacyRegion* self, const Rect& rect) {
    Region region = self->toRegion();
    self->assign(region.subtractSelf(rect));
    return self;
}

}  // extern "C"
