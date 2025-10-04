#include <android/hardware/graphics/composer/2.2/IComposerClient.h>
//#include <android/hidl/base/1.0/DebugInfo.h>
#include <hidl/HidlSupport.h>
#include <hidl/HidlTransportSupport.h>

using namespace android;
using namespace android::hardware;
using namespace android::hardware::graphics::composer::V2_2;
using namespace android::hidl::base::V1_0;

Return<void> IComposerClient::interfaceChain(interfaceChain_cb _hidl_cb) {
    hidl_vec<hidl_string> chains;
    _hidl_cb(chains);
    return Void();
}

Return<void> IComposerClient::debug(const hidl_handle&,
                                    const hidl_vec<hidl_string>&) {
    return Void();
}

Return<void> IComposerClient::interfaceDescriptor(interfaceDescriptor_cb _hidl_cb) {
    _hidl_cb(hidl_string("android.hardware.graphics.composer@2.2::IComposerClient"));
    return Void();
}

Return<void> IComposerClient::getHashChain(getHashChain_cb _hidl_cb) {
    hidl_vec<hidl_array<uint8_t, 32>> hashChain;
    _hidl_cb(hashChain);
    return Void();
}

Return<void> IComposerClient::setHALInstrumentation() {
    return Void();
}

Return<bool> IComposerClient::linkToDeath(const sp<hidl_death_recipient>&, uint64_t) {
    return false;
}

Return<void> IComposerClient::ping() {
    return Void();
}

Return<void> IComposerClient::getDebugInfo(getDebugInfo_cb _hidl_cb) {
    DebugInfo info = {};
    _hidl_cb(info);
    return Void();
}

Return<void> IComposerClient::notifySyspropsChanged() {
    return Void();
}

Return<bool> IComposerClient::unlinkToDeath(const sp<hidl_death_recipient>&) {
    return false;
}
