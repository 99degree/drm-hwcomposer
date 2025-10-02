#pragma once

#include <stdint.h>
#include <vector>
#include <cutils/native_handle.h>   // native_handle_t
#include <utils/Errors.h>           // android::status_t
#include <android/rect.h>           // ARect
#include <ui/PixelFormat.h>
#include <ui/GraphicTypes.h>

using android::status_t;

namespace vendor {

class GrallocMapper {
public:
    GrallocMapper();
    ~GrallocMapper();

    status_t importBufferNoValidate(const native_handle_t* inHandle,
                                    const native_handle_t** outClonedHandle,
                                    const void** outHalToken) const;

    status_t freeBuffer(const native_handle_t* clonedHandle, const void* halToken) const;

    status_t lock(const void* halToken,
                  uint64_t cpuUsage,
                  const ARect& accessRegion,
                  void** outPtr,
                  int32_t* outBytesPerPixel,
                  int32_t* outBytesPerStride) const;

    status_t unlock(const void* halToken) const;

    status_t getPixelFormat(const void* halToken, android::ui::PixelFormat* out) const;
    status_t getDataspace(const void* halToken, android::ui::Dataspace* out) const;
    status_t getBlendMode(const void* halToken, android::ui::BlendMode* out) const;
    status_t getPlaneLayouts(const void* halToken,
                             std::vector<android::ui::PlaneLayout>* out) const;

private:
    GrallocMapper(const GrallocMapper&) = delete;
    GrallocMapper& operator=(const GrallocMapper&) = delete;

    void* mImpl; // IMapper@4.0 pointer stored as void*
    void* ensureMapper() const;

    status_t halImportBuffer(const native_handle_t* handle, const void** outHalToken) const;
    status_t halFreeBuffer(const void* halToken) const;
    status_t halLock(const void* halToken, uint64_t cpuUsage, const ARect& accessRegion,
                     void** outPtr, int32_t* outBpp, int32_t* outStride) const;
    status_t halUnlock(const void* halToken) const;
    status_t halGetUint32(const void* halToken, uint32_t metadataType, uint32_t* out) const;
};

} // namespace vendor
