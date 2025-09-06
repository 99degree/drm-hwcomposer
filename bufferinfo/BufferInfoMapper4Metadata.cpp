#include <algorithm>
#include <optional>
#include <vector>
#include <cstring>

#include <android/hardware/graphics/mapper/4.0/IMapper.h>
#include <android/hardware/graphics/common/1.2/types.h>
#include <gralloctypes/Gralloc4.h>
#include <cutils/native_handle.h>
#include <log/log.h>

#include "BufferInfoMapperMetadata.h" // base class + BufferInfo definition

using android::BufferInfoMapperMetadata;
//using android::BufferInfo;

using android::hardware::graphics::mapper::V4_0::IMapper;
using android::hardware::graphics::mapper::V4_0::Error;
using android::hardware::hidl_vec;
using android::sp;

using android::hardware::graphics::common::V1_2::PlaneLayout;
using android::hardware::graphics::common::V1_2::Dataspace;
using android::hardware::graphics::common::V1_2::BlendMode;

namespace {

// In framework→composer flow, buffer_handle_t is already the imported token; mapper expects void*.
inline void* asMapperToken(buffer_handle_t h) {
    return static_cast<void*>(const_cast<native_handle_t*>(h));
}

// Android dataspace masks (from ui/Dataspace.h)
constexpr uint32_t kDATASPACE_STANDARD_MASK = 0x0003F000;
constexpr uint32_t kDATASPACE_RANGE_MASK    = 0x00000F00;

// Standards
constexpr uint32_t kSTANDARD_BT601_625 = 2u << 12;
constexpr uint32_t kSTANDARD_BT601_525 = 4u << 12;
constexpr uint32_t kSTANDARD_BT709     = 1u << 12;
constexpr uint32_t kSTANDARD_BT2020    = 6u << 12; // treat as Rec.2020 family

// Ranges
constexpr uint32_t kRANGE_FULL    = 1u << 8;
constexpr uint32_t kRANGE_LIMITED = 2u << 8;

inline void mapDataspace(uint32_t dataspace,
                         BufferColorSpace* out_cs,
                         BufferSampleRange* out_range) {
    if (out_cs) {
        const uint32_t stdField = dataspace & kDATASPACE_STANDARD_MASK;
        BufferColorSpace cs = BufferColorSpace::kUndefined;
        switch (stdField) {
            case kSTANDARD_BT709:
                cs = BufferColorSpace::kItuRec709; break;
            case kSTANDARD_BT601_625:
            case kSTANDARD_BT601_525:
                cs = BufferColorSpace::kItuRec601; break;
            case kSTANDARD_BT2020:
                cs = BufferColorSpace::kItuRec2020; break;
            default:
                cs = BufferColorSpace::kUndefined; break;
        }
        *out_cs = cs;
    }
    if (out_range) {
        const uint32_t rngField = dataspace & kDATASPACE_RANGE_MASK;
        BufferSampleRange rng = BufferSampleRange::kUndefined;
        switch (rngField) {
            case kRANGE_FULL:    rng = BufferSampleRange::kFullRange;    break;
            case kRANGE_LIMITED: rng = BufferSampleRange::kLimitedRange; break;
            default:             rng = BufferSampleRange::kUndefined;    break;
        }
        *out_range = rng;
    }
}

inline void mapBlendMode(int32_t androidBlend, BufferBlendMode* out_blend) {
    BufferBlendMode bm = BufferBlendMode::kUndefined;
    switch (androidBlend) {
        case 0: bm = BufferBlendMode::kNone;     break;
        case 1: bm = BufferBlendMode::kPreMult;  break;
        case 2: bm = BufferBlendMode::kCoverage; break;
        default: bm = BufferBlendMode::kUndefined; break;
    }
    if (out_blend) *out_blend = bm;
}

} // namespace

class BufferInfoMapper4Metadata : public BufferInfoMapperMetadata {
public:
    BufferInfoMapper4Metadata() {
        mapper_ = IMapper::getService();
        if (!mapper_) {
            ALOGE("BufferInfoMapper4Metadata: Failed to get IMapper 4.0 service");
        }
    }

    int ImportHandle(buffer_handle_t raw, buffer_handle_t* imported) override {
        if (!raw || !imported) return -EINVAL;
        *imported = raw; // already imported by framework
        return 0;
    }

    void FreeHandle(buffer_handle_t /*handle*/) override {
        // No-op for framework-provided handles
    }

    auto GetBoInfo(buffer_handle_t handle) -> std::optional<BufferInfo> override {
        if (!mapper_ || !handle) return std::nullopt;

        BufferInfo info{};
        for (int i = 0; i < kBufferMaxPlanes; ++i) {
            info.pitches[i]   = 0;
            info.offsets[i]   = 0;
            info.sizes[i]     = 0;
            info.prime_fds[i] = -1;
            info.modifiers[i] = 0;
        }
        info.color_space  = BufferColorSpace::kUndefined;
        info.sample_range = BufferSampleRange::kUndefined;
        info.blend_mode   = BufferBlendMode::kUndefined;

        bool ok = true;

        // Width / Height
        {
            uint64_t w = 0, h = 0;
            ok &= getAndDecode(android::gralloc4::MetadataType_Width,
                               handle, android::gralloc4::decodeWidth, &w);
            ok &= getAndDecode(android::gralloc4::MetadataType_Height,
                               handle, android::gralloc4::decodeHeight, &h);
            info.width  = static_cast<uint32_t>(w);
            info.height = static_cast<uint32_t>(h);
        }

        // DRM fourcc format
        ok &= getAndDecode(android::gralloc4::MetadataType_PixelFormatFourCC,
                           handle, android::gralloc4::decodePixelFormatFourCC, &info.format);

        // Plane layouts
        {
            hidl_vec<uint8_t> enc;
            mapper_->get(asMapperToken(handle),
                         android::gralloc4::MetadataType_PlaneLayouts,
                         [&](Error err, const hidl_vec<uint8_t>& vec) {
                             if (err == Error::NONE) enc = vec;
                         });

            if (enc.size() > 0) {
                std::vector<PlaneLayout> layouts;
                if (android::gralloc4::decodePlaneLayouts(enc, &layouts) == android::OK &&
                    !layouts.empty()) {
                    const int n = std::min<int>(kBufferMaxPlanes, static_cast<int>(layouts.size()));
                    for (int i = 0; i < n; ++i) {
                        info.pitches[i] = static_cast<uint32_t>(layouts[i].strideInBytes);
                        info.offsets[i] = static_cast<uint32_t>(layouts[i].offsetInBytes);
                        info.sizes[i]   = static_cast<uint32_t>(layouts[i].sizeInBytes);
                    }
                } else {
                    ok = false;
                }
            } else {
                ok = false;
            }
        }

        // Pixel format modifier
        {
            uint64_t modifier = 0;
            if (getAndDecode(android::gralloc4::MetadataType_PixelFormatModifier,
                             handle, android::gralloc4::decodePixelFormatModifier, &modifier)) {
                for (int i = 0; i < kBufferMaxPlanes; ++i) {
                    info.modifiers[i] = modifier;
                }
            }
        }

        // Dataspace
        {
            Dataspace ds{};
            if (getAndDecode(android::gralloc4::MetadataType_Dataspace,
                             handle, android::gralloc4::decodeDataspace, &ds)) {
                mapDataspace(static_cast<uint32_t>(ds), &info.color_space, &info.sample_range);
            }
        }

        // BlendMode
        {
            BlendMode bm{};
            if (getAndDecode(android::gralloc4::MetadataType_BlendMode,
                             handle, android::gralloc4::decodeBlendMode, &bm)) {
                mapBlendMode(static_cast<int32_t>(bm), &info.blend_mode);
            }
        }

        // Prime FDs
        {
            const native_handle_t* nh = handle;
            const int maxCopy = std::min(nh->numFds, kBufferMaxPlanes);
            for (int i = 0; i < maxCopy; ++i) {
                info.prime_fds[i] = nh->data[i];
            }
        }

        if (!ok) return std::nullopt;
        return info;
    }

    // If your base declares this as virtual, add `override`. If not, leave as-is.
    int GetFds(buffer_handle_t handle, int* out_fds, int max_fds) {
        if (!handle || !out_fds || max_fds <= 0) return 0;
        const native_handle_t* nh = handle;
        const int count = std::min(nh->numFds, max_fds);
        for (int i = 0; i < count; ++i) {
            out_fds[i] = nh->data[i];
        }
        return count;
    }

private:
    template <typename T, typename DecodeFn>
    bool getAndDecode(const IMapper::MetadataType& type,
                      buffer_handle_t handle,
                      DecodeFn decodeFn,
                      T* out) {
        hidl_vec<uint8_t> encoded;
        mapper_->get(asMapperToken(handle), type,
                     [&](Error err, const hidl_vec<uint8_t>& vec) {
                         if (err == Error::NONE) {
                             encoded = vec;
                         }
                     });
        return encoded.size() > 0 && decodeFn(encoded, out) == android::OK;
    }

    sp<IMapper> mapper_;
};

