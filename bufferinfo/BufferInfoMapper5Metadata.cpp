#include "bufferinfo/BufferInfoMapperMetadata.h" // base class
#include <mapper5/mapper5.h>
#include <dlfcn.h>
#include <log/log.h>

class BufferInfoMapper5Metadata : public BufferInfoMapperMetadata {
public:
    BufferInfoMapper5Metadata() {
        mapper_ = LoadMapper5();
    }
    ~BufferInfoMapper5Metadata() override {
        if (mapper_) {
            mapper_->destroy(mapper_);
            mapper_ = nullptr;
        }
    }

    static bool IsSupported() {
        AIMapper* tmp = LoadMapper5();
        if (!tmp) return false;
        tmp->destroy(tmp);
        return true;
    }

    // Override the import to use Mapper5 instead of GraphicBufferMapper
    bool ImportHandle(buffer_handle_t raw, buffer_handle_t* imported) override {
        if (!mapper_ || !raw || !imported) return false;
        auto err = mapper_->importBuffer(mapper_, raw, imported);
        if (err != AIMAPPER_ERROR_NONE) {
            ALOGE("Mapper5Metadata: importBuffer failed: %d", err);
            return false;
        }
        return true;
    }

    void FreeHandle(buffer_handle_t handle) override {
        if (!mapper_ || !handle) return;
        auto err = mapper_->freeBuffer(mapper_, handle);
        if (err != AIMAPPER_ERROR_NONE) {
            ALOGW("Mapper5Metadata: freeBuffer failed: %d", err);
        }
    }

private:
    static AIMapper* LoadMapper5() {
        void* so = dlopen("/vendor/lib64/hw/mapper.default.so", RTLD_NOW | RTLD_LOCAL);
        if (!so) {
            ALOGE("Mapper5Metadata: dlopen failed: %s", dlerror());
            return nullptr;
        }
        auto create_fn = reinterpret_cast<AIMapper* (*)()>(
            dlsym(so, "AIMapper_createInstance"));
        if (!create_fn) {
            ALOGE("Mapper5Metadata: dlsym AIMapper_createInstance failed");
            dlclose(so);
            return nullptr;
        }
        return create_fn();
    }

    AIMapper* mapper_ = nullptr;
};
