#include <stdint.h>
#include <unordered_map>

#include <cutils/native_handle.h>
#include <utils/Errors.h>
#include <utils/Mutex.h>
#include <utils/Singleton.h>

#include "ui/GrallocMapper.h"  // your vendor-side GrallocMapper (already implemented)

namespace android {

// libui-compatible GraphicBufferMapper singleton used by ComposerResources.
// Only implements the methods ComposerResources actually calls.
class GraphicBufferMapper : public Singleton<GraphicBufferMapper> {
public:
    // Import buffer: clone incoming handle, import into HAL, and return the cloned handle.
    status_t importBufferNoValidate(const native_handle_t* handle,
                                    const native_handle_t** outBufferHandle) {
        if (!handle || !outBufferHandle) return BAD_VALUE;
        if (!mMapper) return NO_INIT;

        const native_handle_t* clone = nullptr;
        const void* halToken = nullptr;
        status_t st = mMapper->importBufferNoValidate(handle, &clone, &halToken);
        if (st != OK) {
            return st;
        }
        if (!clone || !halToken) {
            // Defensive cleanup when HAL import didn't return both
            if (clone) {
                native_handle_close(const_cast<native_handle_t*>(clone));
                native_handle_delete(const_cast<native_handle_t*>(clone));
            }
            return BAD_VALUE;
        }

        {
            Mutex::Autolock _l(mLock);
            mMap.emplace(clone, halToken);
        }

        *outBufferHandle = clone;
        return OK;
    }

    // Free buffer by cloned handle: retrieve HAL token, free in HAL, then close+delete handle.
    status_t freeBuffer(const native_handle_t* bufferHandle) {
        if (!bufferHandle) return BAD_VALUE;
        if (!mMapper) return NO_INIT;

        const void* halToken = nullptr;
        {
            Mutex::Autolock _l(mLock);
            auto it = mMap.find(bufferHandle);
            if (it == mMap.end()) {
                // Unknown handle: best-effort cleanup
                native_handle_close(const_cast<native_handle_t*>(bufferHandle));
                native_handle_delete(const_cast<native_handle_t*>(bufferHandle));
                return BAD_VALUE;
            }
            halToken = it->second;
            mMap.erase(it);
        }

        status_t st = mMapper->freeBuffer(bufferHandle, halToken);

        // Always release the cloned handle regardless of HAL free result
        native_handle_close(const_cast<native_handle_t*>(bufferHandle));
        native_handle_delete(const_cast<native_handle_t*>(bufferHandle));

        return st;
    }

private:
    friend class Singleton<GraphicBufferMapper>;

    GraphicBufferMapper()
        : mMapper(new vendor::GrallocMapper()) {}

    ~GraphicBufferMapper() {
        // Clean up any remaining entries
        Mutex::Autolock _l(mLock);
        for (auto& kv : mMap) {
            const native_handle_t* h = kv.first;
            const void* token = kv.second;
            if (mMapper) {
                (void)mMapper->freeBuffer(h, token);
            }
            native_handle_close(const_cast<native_handle_t*>(h));
            native_handle_delete(const_cast<native_handle_t*>(h));
        }
        mMap.clear();

        delete mMapper;
        mMapper = nullptr;
    }

    GraphicBufferMapper(const GraphicBufferMapper&) = delete;
    GraphicBufferMapper& operator=(const GraphicBufferMapper&) = delete;

    vendor::GrallocMapper* mMapper;

    Mutex mLock;
    std::unordered_map<const native_handle_t*, const void*> mMap;
};

// Explicit template static definitions to satisfy the linker.
template<> Mutex Singleton<GraphicBufferMapper>::sLock;
template<> GraphicBufferMapper* Singleton<GraphicBufferMapper>::sInstance = nullptr;

} // namespace android
