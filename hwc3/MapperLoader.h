#pragma once

#include <android/hardware/graphics/mapper/IMapper.h>
#include <vintf/VintfObject.h>
#include <vintf/ManifestHal.h>
#include <dlfcn.h>
#include <string>
#include <vector>

namespace android {
namespace hardware {
namespace graphics {
namespace mapper {
namespace utils {

class MapperLoader {
public:
    static MapperLoader* getInstance() {
        static MapperLoader instance;
        return instance.valid_ ? &instance : nullptr;
    }

    AIMapper_Error loadMapper(AIMapper** outMapper) const {
        if (!valid_) return AIMAPPER_ERROR_NO_RESOURCES;
        auto loadFn = reinterpret_cast<AIMapper_Error(*)(AIMapper**)>(
            dlsym(libHandle_, "AIMapper_loadIMapper"));
        if (!loadFn) return AIMAPPER_ERROR_NO_RESOURCES;
        return loadFn(outMapper);
    }

private:
    MapperLoader() {
        using namespace android::vintf;
        auto manifest = VintfObject::GetDeviceHalManifest();
        if (manifest == nullptr) return;

        std::vector<std::string> instances;
        if (!manifest->getInstances("mapper", {5, 0}, &instances) || instances.empty())
            return;

        const std::string& instance = instances.front();
#if defined(__LP64__)
        std::string path = "/vendor/lib64/hw/mapper." + instance + ".so";
#else
        std::string path = "/vendor/lib/hw/mapper." + instance + ".so";
#endif
        libHandle_ = dlopen(path.c_str(), RTLD_NOW | RTLD_LOCAL);
        if (!libHandle_) return;

        valid_ = true;
    }

    ~MapperLoader() {
        if (libHandle_) dlclose(libHandle_);
    }

    void* libHandle_ = nullptr;
    bool valid_ = false;
};

} // namespace utils
} // namespace mapper
} // namespace graphics
} // namespace hardware
} // namespace android
