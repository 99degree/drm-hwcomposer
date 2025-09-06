#pragma once
#include <cstdint>
#include <hardware/gralloc.h> // native_handle_t

namespace android {

class Rect {
public:
    int left, top, right, bottom;
};

class GraphicBufferMapper {
public:
    static GraphicBufferMapper& get();

    int getWidth(const native_handle_t* handle, uint32_t* outWidth) const;
    int getHeight(const native_handle_t* handle, uint32_t* outHeight) const;
    int getStride(const native_handle_t* handle, uint32_t* outStride) const;
    int getFormat(const native_handle_t* handle, int32_t* outFormat) const;

    int lock(const native_handle_t* handle, uint32_t usage,
             const Rect& bounds, void** vaddr) const;
    int unlock(const native_handle_t* handle) const;

private:
    GraphicBufferMapper();
    ~GraphicBufferMapper();
    GraphicBufferMapper(const GraphicBufferMapper&) = delete;
    GraphicBufferMapper& operator=(const GraphicBufferMapper&) = delete;

    struct Impl;
    Impl* pImpl;
};

} // namespace android
