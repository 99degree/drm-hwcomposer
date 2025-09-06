#include "GrallocCompat.h"

#include <hardware/gralloc.h>
#include <hardware/hardware.h>
#include <cutils/native_handle.h>

#include <mutex>

class GrallocCompatPreHal : public IGrallocCompat {
public:
    GrallocCompatPreHal() {
        const hw_module_t* module = nullptr;
        if (hw_get_module(GRALLOC_HARDWARE_MODULE_ID, &module) == 0) {
            gralloc_ = reinterpret_cast<const gralloc_module_t*>(module);
            // alloc_device_t is optional if you only need lock/unlock
            gralloc_open(module, &allocDev_);
        }
    }

    ~GrallocCompatPreHal() override {
        if (allocDev_) {
            gralloc_close(allocDev_);
            allocDev_ = nullptr;
        }
    }

    bool importBuffer(const native_handle_t* handle, GrallocBuffer* out) override {
        if (!gralloc_ || !handle || !out) return false;
        if (gralloc_->registerBuffer) {
            if (gralloc_->registerBuffer(gralloc_, handle) != 0) return false;
        }
        out->handle = handle;
        return true;
    }

    void freeBuffer(GrallocBuffer* buf) override {
        if (!gralloc_ || !buf || !buf->handle) return;
        if (gralloc_->unregisterBuffer) {
            gralloc_->unregisterBuffer(gralloc_, buf->handle);
        }
        buf->handle = nullptr;
    }

    bool getWidth(const GrallocBuffer& /*buf*/, uint32_t* /*out*/) override {
        // Pre‑HIDL gralloc doesn’t have metadata helpers — width/height/stride
        // must be tracked by your own code when you allocate/import.
        return false;
    }

    bool getHeight(const GrallocBuffer& /*buf*/, uint32_t* /*out*/) override {
        return false;
    }

    bool getFormat(const GrallocBuffer& /*buf*/, int32_t* /*out*/) override {
        return false;
    }

    bool getStride(const GrallocBuffer& /*buf*/, uint32_t* /*out*/) override {
        return false;
    }

    bool lock(const GrallocBuffer& buf, uint64_t usage,
              int l, int t, int r, int b,
              void** out_addr, int* out_bpp, int* out_stride_bytes) override {
        if (!gralloc_ || !buf.handle || !out_addr) return false;
        int err = gralloc_->lock(gralloc_, buf.handle,
                                 static_cast<int>(usage),
                                 l, t, r - l, b - t,
                                 out_addr);
        if (err != 0) return false;
        if (out_bpp) *out_bpp = 4; // assume RGBA_8888 unless you track format
        if (out_stride_bytes) *out_stride_bytes = 0; // unknown without extra info
        return true;
    }

    bool unlock(const GrallocBuffer& buf) override {
        if (!gralloc_ || !buf.handle) return false;
        return gralloc_->unlock(gralloc_, buf.handle) == 0;
    }

private:
    const gralloc_module_t* gralloc_ = nullptr;
    alloc_device_t* allocDev_ = nullptr;
};

// Factory
std::unique_ptr<IGrallocCompat> CreateGrallocCompat() {
    return std::make_unique<GrallocCompatPreHal>();
}
