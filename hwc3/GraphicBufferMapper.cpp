#include "GraphicBufferMapper.h"
#include "GrallocCompat.h" // your AIDL/HIDL abstraction

namespace android {

struct GraphicBufferMapper::Impl {
    std::unique_ptr<IGrallocCompat> gralloc;
    Impl() { gralloc = CreateGrallocCompat(); }
};

GraphicBufferMapper& GraphicBufferMapper::get() {
    static GraphicBufferMapper instance;
    return instance;
}

GraphicBufferMapper::GraphicBufferMapper() : pImpl(new Impl) {}
GraphicBufferMapper::~GraphicBufferMapper() { delete pImpl; }

int GraphicBufferMapper::getWidth(const native_handle_t* handle, uint32_t* outWidth) const {
    GrallocBuffer buf{handle};
    return pImpl->gralloc->getWidth(buf, outWidth) ? 0 : -EINVAL;
}

int GraphicBufferMapper::getHeight(const native_handle_t* handle, uint32_t* outHeight) const {
    GrallocBuffer buf{handle};
    return pImpl->gralloc->getHeight(buf, outHeight) ? 0 : -EINVAL;
}

int GraphicBufferMapper::getStride(const native_handle_t* handle, uint32_t* outStride) const {
    GrallocBuffer buf{handle};
    return pImpl->gralloc->getStride(buf, outStride) ? 0 : -EINVAL;
}

int GraphicBufferMapper::getFormat(const native_handle_t* handle, int32_t* outFormat) const {
    GrallocBuffer buf{handle};
    return pImpl->gralloc->getFormat(buf, outFormat) ? 0 : -EINVAL;
}

int GraphicBufferMapper::lock(const native_handle_t* handle, uint32_t usage,
                              const Rect& bounds, void** vaddr) const {
    GrallocBuffer buf{handle};
    int bpp = 0, strideBytes = 0;
    return pImpl->gralloc->lock(buf, usage, bounds.left, bounds.top, bounds.right, bounds.bottom,
                                vaddr, &bpp, &strideBytes) ? 0 : -EINVAL;
}

int GraphicBufferMapper::unlock(const native_handle_t* handle) const {
    GrallocBuffer buf{handle};
    return pImpl->gralloc->unlock(buf) ? 0 : -EINVAL;
}

} // namespace android
