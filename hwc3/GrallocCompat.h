// GrallocCompat.h
#pragma once
#include <memory>
#include <cstdint>
#include <hardware/gralloc.h> // native_handle_t

struct GrallocBuffer {
  const native_handle_t* handle = nullptr;
};

class IGrallocCompat {
public:
  virtual ~IGrallocCompat() = default;
  virtual bool importBuffer(const native_handle_t* handle, GrallocBuffer* out) = 0;
  virtual void freeBuffer(GrallocBuffer* buf) = 0;

  virtual bool getWidth(const GrallocBuffer& buf, uint32_t* out) = 0;
  virtual bool getHeight(const GrallocBuffer& buf, uint32_t* out) = 0;
  virtual bool getFormat(const GrallocBuffer& buf, int32_t* out) = 0;
  virtual bool getStride(const GrallocBuffer& buf, uint32_t* out) = 0;

  virtual bool lock(const GrallocBuffer& buf, uint64_t usage,
                    int left, int top, int right, int bottom,
                    void** out_addr, int* out_bytes_per_pixel, int* out_stride_bytes) = 0;
  virtual bool unlock(const GrallocBuffer& buf) = 0;
};

std::unique_ptr<IGrallocCompat> CreateGrallocCompat();
