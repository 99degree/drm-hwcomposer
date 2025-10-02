#include "ui/GrallocMapper.h"

#include <android/hardware/graphics/mapper/4.0/IMapper.h>
#include <android/hardware/graphics/common/1.2/types.h>
#include <hidl/HidlSupport.h>
#include <hidl/Status.h>
#include <cutils/native_handle.h>
#include <utils/Log.h>

using ::android::sp;
using ::android::hardware::graphics::mapper::V4_0::IMapper;
using ::android::hardware::graphics::mapper::V4_0::Error;
using HalRect = ::android::hardware::graphics::mapper::V4_0::IMapper::Rect;
using MetadataType = ::android::hardware::graphics::mapper::V4_0::IMapper::MetadataType;
using ::android::hardware::hidl_handle;
using ::android::hardware::hidl_vec;

namespace vendor {

namespace {
inline HalRect toHalRect(const ARect& r) {
    HalRect hr{};
    hr.left   = r.left;
    hr.top    = r.top;
    hr.width  = r.right  - r.left;
    hr.height = r.bottom - r.top;
    return hr;
}

constexpr uint32_t kMetadata_PixelFormatRequested = 0x00010001u;
constexpr uint32_t kMetadata_Dataspace            = 0x00010002u;
constexpr uint32_t kMetadata_BlendMode            = 0x00010003u;
} // namespace

GrallocMapper::GrallocMapper() : mImpl(nullptr) {}
GrallocMapper::~GrallocMapper() {}

void* GrallocMapper::ensureMapper() const {
    if (mImpl) return mImpl;
    static sp<IMapper> sMapper = IMapper::getService();
    const_cast<GrallocMapper*>(this)->mImpl = reinterpret_cast<void*>(sMapper.get());
    return mImpl;
}

status_t GrallocMapper::halImportBuffer(const native_handle_t* handle,
                                        const void** outHalToken) const {
    auto* mapper = reinterpret_cast<IMapper*>(ensureMapper());
    if (!mapper) return android::NO_INIT;

    hidl_handle hh(const_cast<native_handle_t*>(handle));
    status_t st = android::UNKNOWN_ERROR;
    void* halBuffer = nullptr;

    auto cb = [&](Error err, void* buf) {
        if (err == Error::NONE) {
            halBuffer = buf;
            st = android::OK;
        } else {
            st = android::BAD_VALUE;
        }
    };
    mapper->importBuffer(hh, cb);
    if (st == android::OK && halBuffer) {
        *outHalToken = static_cast<const void*>(halBuffer);
    }
    return st;
}

status_t GrallocMapper::halFreeBuffer(const void* halToken) const {
    auto* mapper = reinterpret_cast<IMapper*>(ensureMapper());
    if (!mapper) return android::NO_INIT;
    void* buf = const_cast<void*>(halToken);
    Error err = mapper->freeBuffer(buf);
    return (err == Error::NONE) ? android::OK : android::BAD_VALUE;
}

status_t GrallocMapper::importBufferNoValidate(const native_handle_t* inHandle,
                                               const native_handle_t** outClonedHandle,
                                               const void** outHalToken) const {
    if (!inHandle || !outClonedHandle || !outHalToken) return android::BAD_VALUE;

    native_handle_t* clone = native_handle_clone(inHandle);
    if (!clone) return android::NO_MEMORY;

    const void* halToken = nullptr;
    status_t st = halImportBuffer(inHandle, &halToken);
    if (st != android::OK || !halToken) {
        native_handle_close(clone);
        native_handle_delete(clone);
        return st != android::OK ? st : android::BAD_VALUE;
    }

    *outClonedHandle = clone;
    *outHalToken     = halToken;
    return android::OK;
}

status_t GrallocMapper::freeBuffer(const native_handle_t* clonedHandle,
                                   const void* halToken) const {
    status_t st = halFreeBuffer(halToken);
    if (clonedHandle) {
        native_handle_close(const_cast<native_handle_t*>(clonedHandle));
        native_handle_delete(const_cast<native_handle_t*>(clonedHandle));
    }
    return st;
}

status_t GrallocMapper::halLock(const void* halToken,
                                uint64_t cpuUsage,
                                const ARect& accessRegion,
                                void** outPtr,
                                int32_t* /*outBpp*/,
                                int32_t* /*outStride*/) const {
    auto* mapper = reinterpret_cast<IMapper*>(ensureMapper());
    if (!mapper || !outPtr) return android::BAD_VALUE;

    void* buf = const_cast<void*>(halToken);
    HalRect rect = toHalRect(accessRegion);
    hidl_handle fence;

    status_t st = android::UNKNOWN_ERROR;
    void* addr  = nullptr;

    auto cb = [&](Error err, void* vaddr) {
        if (err == Error::NONE) {
            addr = vaddr;
            st   = android::OK;
        } else {
            st = android::BAD_VALUE;
        }
    };
    mapper->lock(buf, cpuUsage, rect, fence, cb);

    if (st == android::OK) {
        *outPtr = addr;
    }
    return st;
}

status_t GrallocMapper::lock(const void* halToken,
                             uint64_t cpuUsage,
                             const ARect& accessRegion,
                             void** outPtr,
                             int32_t* outBytesPerPixel,
                             int32_t* outBytesPerStride) const {
    return halLock(halToken, cpuUsage, accessRegion,
                   outPtr, outBytesPerPixel, outBytesPerStride);
}

status_t GrallocMapper::halUnlock(const void* halToken) const {
    auto* mapper = reinterpret_cast<IMapper*>(ensureMapper());
    if (!mapper) return android::BAD_VALUE;
    void* buf = const_cast<void*>(halToken);

    status_t st = android::UNKNOWN_ERROR;
    auto cb = [&](Error err, const ::android::hardware::hidl_handle&) {
        st = (err == Error::NONE) ? android::OK : android::BAD_VALUE;
    };
    mapper->unlock(buf, cb);
    return st;
}

status_t GrallocMapper::unlock(const void* halToken) const {
    return halUnlock(halToken);
}

status_t GrallocMapper::halGetUint32(const void* halToken,
                                     uint32_t metadataKey,
                                     uint32_t* out) const {
    auto* mapper = reinterpret_cast<IMapper*>(ensureMapper());
    if (!mapper || !out) return android::BAD_VALUE;
    void* buf = const_cast<void*>(halToken);

    MetadataType type;
    type.value = metadataKey;

    status_t st = android::UNKNOWN_ERROR;
    auto cb = [&](Error err, const hidl_vec<uint8_t>& vec) {
        if (err != Error::NONE || vec.size() < sizeof(uint32_t)) {
            st = android::BAD_VALUE;
            return;
        }
        uint32_t val;
        memcpy(&val, vec.data(), sizeof(uint32_t));
        *out = val;
        st = android::OK;
    };
    mapper->get(buf, type, cb);
    return st;
}

status_t GrallocMapper::getPixelFormat(const void* halToken,
                                       android::ui::PixelFormat* out) const {
    if (!out) return android::BAD_VALUE;
    uint32_t raw = 0;
    status_t st = halGetUint32(halToken, kMetadata_PixelFormatRequested, &raw);
    if (st != android::OK) return st;
    *out = static_cast<android::ui::PixelFormat>(raw);
    return android::OK;
}

status_t GrallocMapper::getDataspace(const void* halToken,
                                     android::ui::Dataspace* out) const {
    if (!out) return android::BAD_VALUE;
    uint32_t raw = 0;
    status_t st = halGetUint32(halToken, kMetadata_Dataspace, &raw);
    if (st != android::OK) return st;
    *out = static_cast<android::ui::Dataspace>(raw);
    return android::OK;
}

status_t GrallocMapper::getBlendMode(const void* halToken,
                                     android::ui::BlendMode* out) const {
    if (!out) return android::BAD_VALUE;
    uint32_t raw = 0;
    status_t st = halGetUint32(halToken, kMetadata_BlendMode, &raw);
    if (st != android::OK) return st;
    *out = static_cast<android::ui::BlendMode>(raw);
    return android::OK;
}

status_t GrallocMapper::getPlaneLayouts(const void* halToken,
                                        std::vector<android::ui::PlaneLayout>* out) const {
    if (!out) return android::BAD_VALUE;
    out->clear();
    // TODO: query mapper->get() for plane layout blob and decode per device schema.
    return android::OK;
}

} // namespace vendor
