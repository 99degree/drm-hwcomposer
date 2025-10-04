/*
 * Simplified HwcLoader.h
 * Only supports HWC2 devices via HwcHal
 */

#pragma once

#ifndef LOG_TAG
#warning "HwcLoader.h included without LOG_TAG"
#endif

#include <memory>

#include <composer-hal/2.1/Composer.h>
#include <composer-passthrough/2.1/HwcHal.h>
#include <hardware/hardware.h>
#include <hardware/hwcomposer2.h>
#include <log/log.h>

// Your backend must export this symbol
extern "C" {
    extern hw_module_t HAL_MODULE_INFO_SYM;
}

namespace android {
namespace hardware {
namespace graphics {
namespace composer {
namespace V2_1 {
namespace passthrough {

class HwcLoader {
public:
    static IComposer* load() {
        const hw_module_t* module = loadModule();
        if (!module) {
            return nullptr;
        }

        auto hal = createHal(module);
        if (!hal) {
            return nullptr;
        }

        return createComposer(std::move(hal)).release();
    }

    // load hwcomposer2 module
    static const hw_module_t* loadModule() {
        const hw_module_t* module = &HAL_MODULE_INFO_SYM;
	return module;
    }

    // create a ComposerHal instance
    static std::unique_ptr<hal::ComposerHal> createHal(const hw_module_t* module) {
        hw_device_t* device = nullptr;
        int error = module->methods->open(module, HWC_HARDWARE_COMPOSER, &device);
        if (error) {
            ALOGE("failed to open hwcomposer2 device: %s", strerror(-error));
            return nullptr;
        }

        hwc2_device_t* hwc2 = reinterpret_cast<hwc2_device_t*>(device);
        auto hal = std::make_unique<HwcHal>();
        return hal->initWithDevice(hwc2, /*takeOwnership*/ true) ? std::move(hal) : nullptr;
    }

    // create an IComposer instance
    static std::unique_ptr<IComposer> createComposer(std::unique_ptr<hal::ComposerHal> hal) {
        return hal::Composer::create(std::move(hal));
    }
};

}  // namespace passthrough
}  // namespace V2_1
}  // namespace composer
}  // namespace graphics
}  // namespace hardware
}  // namespace android
