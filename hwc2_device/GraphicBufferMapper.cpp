// vendor_buffer_ops_vndk34.cpp
// Vendor-safe buffer wrapper using VNDK v34 include_vndk/ui/GraphicBufferMapper.h
// No libui linkage. Works directly with buffer_handle_t and GraphicBufferMapper.

// Build notes:
// - Ensure your compiler include paths contain:
//   frameworks/native/libs/ui/include_vndk
//   frameworks/native/libs/gralloc/types/include (transitively pulled by ui/Gralloc.h)
// - This code matches the include_vndk signatures (no fence overloads for lock/unlock).

#define LOG_TAG "VendorBufferOps"
#define ATRACE_TAG ATRACE_TAG_GRAPHICS
//#define LOG_NDEBUG 0

#include <ui/GraphicBufferMapper.h>
#include <ui/PixelFormat.h>
#include <ui/Rect.h>
#include <ui/GraphicTypes.h>
#include <system/graphics.h>

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wzero-length-array"
#include <sync/sync.h>
#pragma clang diagnostic pop

#include <utils/Log.h>
#include <utils/Trace.h>

#include <optional>
#include <string>
#include <vector>
#include <unistd.h>

#define VendorBuffer GraphicBuffer

namespace android {

// Vendor-safe wrapper that owns a buffer_handle_t and delegates to GraphicBufferMapper.
// It avoids libui's GraphicBuffer entirely.
class VendorBuffer {
public:
    VendorBuffer() = default;

    // Import and validate a buffer from a raw native_handle_t (caller-owned).
    // On success, this wrapper owns the imported buffer_handle_t and must free it.
    status_t importFromRawHandle(const native_handle_t* rawHandle,
                                 uint32_t width,
                                 uint32_t height,
                                 uint32_t layerCount,
                                 PixelFormat format,
                                 uint64_t usage,
                                 uint32_t stride) {
        ATRACE_CALL();
        if (mHandle) {
            ALOGW("Re-importing while a buffer is already held; freeing old handle");
            GraphicBufferMapper::getInstance().freeBuffer(mHandle);
            mHandle = nullptr;
        }

        buffer_handle_t bufferHandle = nullptr;
        status_t error = GraphicBufferMapper::getInstance().importBuffer(
                rawHandle, width, height, layerCount, format, usage, stride, &bufferHandle);
        if (error != NO_ERROR) {
            ALOGE("importBuffer failed: %d", error);
            return error;
        }

        mHandle = bufferHandle;
        mWidth = width;
        mHeight = height;
        mLayerCount = layerCount;
        mFormat = format;
        mUsage = usage;
        mStride = stride;
        return NO_ERROR;
    }

    // Import without validate (if upstream already validated).
    status_t importNoValidate(const native_handle_t* rawHandle) {
        ATRACE_CALL();
        if (mHandle) {
            GraphicBufferMapper::getInstance().freeBuffer(mHandle);
            mHandle = nullptr;
        }
        return GraphicBufferMapper::getInstance().importBufferNoValidate(rawHandle, &mHandle);
    }

    // Lock for CPU access (include_vndk signature: no fence overload).
    status_t lock(uint32_t usage,
                  const Rect& bounds,
                  void** vaddr,
                  int32_t* outBytesPerPixel = nullptr,
                  int32_t* outBytesPerStride = nullptr) const {
        ATRACE_CALL();
        if (!mHandle) return BAD_VALUE;
        return GraphicBufferMapper::getInstance().lock(
            mHandle, usage, bounds, vaddr, outBytesPerPixel, outBytesPerStride);
    }

    // Lock YCbCr layout (include_vndk signature: no fence overload).
    status_t lockYCbCr(uint32_t usage,
                       const Rect& bounds,
                       android_ycbcr* ycbcr) const {
        ATRACE_CALL();
        if (!mHandle) return BAD_VALUE;
        return GraphicBufferMapper::getInstance().lockYCbCr(
            mHandle, usage, bounds, ycbcr);
    }

    // Unlock (include_vndk signature: no outFence; mapper handles sync internally).
    status_t unlock() const {
        ATRACE_CALL();
        if (!mHandle) return BAD_VALUE;
        return GraphicBufferMapper::getInstance().unlock(mHandle);
    }

    // Free the imported buffer; after this, the wrapper holds no buffer.
    status_t free() {
        ATRACE_CALL();
        if (!mHandle) return NO_ERROR;
        status_t ok = GraphicBufferMapper::getInstance().freeBuffer(mHandle);
        mHandle = nullptr;
        return ok;
    }

    // Transport size (for parcel/IPC scenarios).
    void getTransportSize(uint32_t* outNumFds, uint32_t* outNumInts) const {
        if (!mHandle) { *outNumFds = 0; *outNumInts = 0; return; }
        GraphicBufferMapper::getInstance().getTransportSize(mHandle, outNumFds, outNumInts);
    }

    // Compatibility / support check
    status_t isSupported(uint32_t width,
                         uint32_t height,
                         PixelFormat format,
                         uint32_t layerCount,
                         uint64_t usage,
                         bool* outSupported) const {
        return GraphicBufferMapper::getInstance().isSupported(
            width, height, format, layerCount, usage, outSupported);
    }

    // Gralloc4 metadata (available via mapper in v34 include_vndk)
    status_t getBufferId(uint64_t* outBufferId) const {
        if (!mHandle) return BAD_VALUE;
        return GraphicBufferMapper::getInstance().getBufferId(mHandle, outBufferId);
    }
    status_t getName(std::string* outName) const {
        if (!mHandle) return BAD_VALUE;
        return GraphicBufferMapper::getInstance().getName(mHandle, outName);
    }
    status_t getWidthMeta(uint64_t* outWidth) const {
        if (!mHandle) return BAD_VALUE;
        return GraphicBufferMapper::getInstance().getWidth(mHandle, outWidth);
    }
    status_t getHeightMeta(uint64_t* outHeight) const {
        if (!mHandle) return BAD_VALUE;
        return GraphicBufferMapper::getInstance().getHeight(mHandle, outHeight);
    }
    status_t getLayerCountMeta(uint64_t* outLayers) const {
        if (!mHandle) return BAD_VALUE;
        return GraphicBufferMapper::getInstance().getLayerCount(mHandle, outLayers);
    }
    status_t getPixelFormatRequested(ui::PixelFormat* outReq) const {
        if (!mHandle) return BAD_VALUE;
        return GraphicBufferMapper::getInstance().getPixelFormatRequested(mHandle, outReq);
    }
    status_t getPixelFormatFourCC(uint32_t* outFourCC) const {
        if (!mHandle) return BAD_VALUE;
        return GraphicBufferMapper::getInstance().getPixelFormatFourCC(mHandle, outFourCC);
    }
    status_t getPixelFormatModifier(uint64_t* outModifier) const {
        if (!mHandle) return BAD_VALUE;
        return GraphicBufferMapper::getInstance().getPixelFormatModifier(mHandle, outModifier);
    }
    status_t getUsageMeta(uint64_t* outUsage) const {
        if (!mHandle) return BAD_VALUE;
        return GraphicBufferMapper::getInstance().getUsage(mHandle, outUsage);
    }
    status_t getAllocationSize(uint64_t* outSize) const {
        if (!mHandle) return BAD_VALUE;
        return GraphicBufferMapper::getInstance().getAllocationSize(mHandle, outSize);
    }
    status_t getProtectedContent(uint64_t* outProt) const {
        if (!mHandle) return BAD_VALUE;
        return GraphicBufferMapper::getInstance().getProtectedContent(mHandle, outProt);
    }
    status_t getCompression(aidl::android::hardware::graphics::common::ExtendableType* outExt) const {
        if (!mHandle) return BAD_VALUE;
        return GraphicBufferMapper::getInstance().getCompression(mHandle, outExt);
    }
    status_t getCompression(ui::Compression* outComp) const {
        if (!mHandle) return BAD_VALUE;
        return GraphicBufferMapper::getInstance().getCompression(mHandle, outComp);
    }
    status_t getInterlaced(aidl::android::hardware::graphics::common::ExtendableType* outExt) const {
        if (!mHandle) return BAD_VALUE;
        return GraphicBufferMapper::getInstance().getInterlaced(mHandle, outExt);
    }
    status_t getInterlaced(ui::Interlaced* outInterlaced) const {
        if (!mHandle) return BAD_VALUE;
        return GraphicBufferMapper::getInstance().getInterlaced(mHandle, outInterlaced);
    }
    status_t getChromaSiting(aidl::android::hardware::graphics::common::ExtendableType* outExt) const {
        if (!mHandle) return BAD_VALUE;
        return GraphicBufferMapper::getInstance().getChromaSiting(mHandle, outExt);
    }
    status_t getChromaSiting(ui::ChromaSiting* outSit) const {
        if (!mHandle) return BAD_VALUE;
        return GraphicBufferMapper::getInstance().getChromaSiting(mHandle, outSit);
    }
    status_t getPlaneLayouts(std::vector<ui::PlaneLayout>* outLayouts) const {
        if (!mHandle) return BAD_VALUE;
        return GraphicBufferMapper::getInstance().getPlaneLayouts(mHandle, outLayouts);
    }
    status_t getDataspace(ui::Dataspace* outDataspace) const {
        if (!mHandle) return BAD_VALUE;
        return GraphicBufferMapper::getInstance().getDataspace(mHandle, outDataspace);
    }
    status_t setDataspace(ui::Dataspace dataspace) const {
        if (!mHandle) return BAD_VALUE;
        return GraphicBufferMapper::getInstance().setDataspace(mHandle, dataspace);
    }
    status_t getBlendMode(ui::BlendMode* outBlend) const {
        if (!mHandle) return BAD_VALUE;
        return GraphicBufferMapper::getInstance().getBlendMode(mHandle, outBlend);
    }
    status_t getSmpte2086(std::optional<ui::Smpte2086>* outMeta) const {
        if (!mHandle) return BAD_VALUE;
        return GraphicBufferMapper::getInstance().getSmpte2086(mHandle, outMeta);
    }
    status_t setSmpte2086(std::optional<ui::Smpte2086> meta) const {
        if (!mHandle) return BAD_VALUE;
        return GraphicBufferMapper::getInstance().setSmpte2086(mHandle, meta);
    }
    status_t getCta861_3(std::optional<ui::Cta861_3>* outMeta) const {
        if (!mHandle) return BAD_VALUE;
        return GraphicBufferMapper::getInstance().getCta861_3(mHandle, outMeta);
    }
    status_t setCta861_3(std::optional<ui::Cta861_3> meta) const {
        if (!mHandle) return BAD_VALUE;
        return GraphicBufferMapper::getInstance().setCta861_3(mHandle, meta);
    }
    status_t getSmpte2094_40(std::optional<std::vector<uint8_t>>* outMeta) const {
        if (!mHandle) return BAD_VALUE;
        return GraphicBufferMapper::getInstance().getSmpte2094_40(mHandle, outMeta);
    }
    status_t setSmpte2094_40(std::optional<std::vector<uint8_t>> meta) const {
        if (!mHandle) return BAD_VALUE;
        return GraphicBufferMapper::getInstance().setSmpte2094_40(mHandle, meta);
    }
    status_t getSmpte2094_10(std::optional<std::vector<uint8_t>>* outMeta) const {
        if (!mHandle) return BAD_VALUE;
        return GraphicBufferMapper::getInstance().getSmpte2094_10(mHandle, outMeta);
    }
    status_t setSmpte2094_10(std::optional<std::vector<uint8_t>> meta) const {
        if (!mHandle) return BAD_VALUE;
        return GraphicBufferMapper::getInstance().setSmpte2094_10(mHandle, meta);
    }

    // Basic cached properties (set on import for convenience).
    uint32_t width() const { return mWidth; }
    uint32_t height() const { return mHeight; }
    uint32_t stride() const { return mStride; }
    uint64_t usage() const { return mUsage; }
    PixelFormat format() const { return mFormat; }
    uint32_t layerCount() const { return mLayerCount; }
    buffer_handle_t handle() const { return mHandle; }

private:
    buffer_handle_t mHandle = nullptr;
    uint32_t mWidth = 0;
    uint32_t mHeight = 0;
    uint32_t mLayerCount = 1;
    PixelFormat mFormat = PIXEL_FORMAT_UNKNOWN; // include_vndk defines this at global scope
    uint64_t mUsage = 0;
    uint32_t mStride = 0;
};

} // namespace android

// ----------------------------
// Example usage (pseudo-code):
// ----------------------------
//
// native_handle_t* raw = /* from your allocator */;
// android::VendorBuffer vb;
// vb.importFromRawHandle(raw, w, h, /*layers*/1, HAL_PIXEL_FORMAT_RGBA_8888, usage, stride);
//
// void* addr = nullptr;
// vb.lock(GRALLOC_USAGE_SW_READ_OFTEN, android::Rect(w, h), &addr);
// // ... use addr ...
// vb.unlock();
//
// vb.free();
//
// End of file.
