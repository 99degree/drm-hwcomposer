#include "bufferinfo/BufferInfoMinigbm.h"

#include <fcntl.h>
#include <unistd.h>
#include <cstring>
#include <cerrno>

#include <log/log.h>

// Optional gralloc4 helpers — used opportunistically if present
#include <gralloctypes/Gralloc4.h>

namespace android {

using ::android::gralloc4::getWidth;
using ::android::gralloc4::getHeight;
using ::android::gralloc4::getStride;
using ::android::gralloc4::getPixelFormatFourCC;
using ::android::gralloc4::getModifier;

namespace {

// Minimal cros_gralloc_handle layout approximation used by minigbm.
// If your tree has the official header, include it instead.
struct cros_gralloc_handle_t {
  int numFds;
  int numInts;
  // data[]: first numFds are fds; following ints contain metadata.
  // Common minigbm/cros layout (may vary by branch):
  // int magic, int width, int height, int format, int usages, int stride (bytes),
  // uint64_t modifier (may be split into two ints), plus per-plane offsets/strides.
  // We handle the common case for single-plane linear/modifier buffers.
};

bool TryParseCrosHandle(buffer_handle_t handle, BoInfo& out) {
  const native_handle_t* nh = reinterpret_cast<const native_handle_t*>(handle);
  if (!nh || nh->numFds <= 0) return false;

  // Heuristics: pull fds
  out.fds.clear();
  for (int i = 0; i < nh->numFds; ++i) {
    int fd = nh->data[i];
    if (fd >= 0) out.fds.push_back(fd);
  }
  if (out.fds.empty()) return false;

  // Integers start after fds
  const int* ints = &nh->data[nh->numFds];
  int num_ints = nh->numInts;

  // Very common ordering in minigbm-based handles:
  // [magic?, width, height, drm_fourcc, usage, stride_bytes, modifier_lo, modifier_hi, ...]
  // We do sanity checks as we go.
  if (num_ints < 5) return false;

  // Try to infer width/height/format/stride
  // Skip an optional magic field if present; detect via basic range checks.
  int idx = 0;
  // If first int is unreasonably large to be width, we assume it's a magic
  if (ints[idx] < 1 || ints[idx] > 16384) {
    // Could be magic. Peek next two as width/height
    if (num_ints >= 6) idx = 1; // shift assuming [magic, w, h, ...]
  }
  uint32_t w = static_cast<uint32_t>(ints[idx + 0]);
  uint32_t h = static_cast<uint32_t>(ints[idx + 1]);
  uint32_t fourcc = static_cast<uint32_t>(ints[idx + 2]);
  uint32_t stride = static_cast<uint32_t>(ints[idx + 4]); // often usage at +3, stride at +4

  // Basic sanity
  if (w == 0 || h == 0 || stride == 0) return false;

  // Modifier (optional)
  uint64_t mod = 0;
  if (num_ints >= idx + 7) {
    uint32_t mod_lo = static_cast<uint32_t>(ints[idx + 5]);
    uint32_t mod_hi = static_cast<uint32_t>(ints[idx + 6]);
    mod = (static_cast<uint64_t>(mod_hi) << 32) | mod_lo;
  }

  out.width = w;
  out.height = h;
  out.format = fourcc;
  out.stride = stride;
  out.modifier = mod;
  return true;
}

} // namespace

BufferInfoMinigbm::BufferInfoMinigbm() = default;

BufferInfoMinigbm::~BufferInfoMinigbm() {
  std::lock_guard<std::mutex> lock(mtx_);
  for (auto& kv : cache_) {
    if (kv.second.bo) {
      gbm_bo_destroy(kv.second.bo);
      kv.second.bo = nullptr;
    }
  }
  cache_.clear();
  if (gbm_) {
    gbm_device_destroy(gbm_);
    gbm_ = nullptr;
  }
  if (drm_fd_ >= 0) {
    close(drm_fd_);
    drm_fd_ = -1;
  }
}

bool BufferInfoMinigbm::IsSupported() {
  // Cheap probe: try to open a render node and create a gbm_device
  int fd = -1;
  const char* candidates[] = {
    "/dev/dri/renderD128",
    "/dev/dri/renderD129",
    "/dev/dri/card0"
  };
  gbm_device* dev = nullptr;
  for (const char* path : candidates) {
    fd = TEMP_FAILURE_RETRY(open(path, O_RDWR | O_CLOEXEC));
    if (fd >= 0) {
      dev = gbm_create_device(fd);
      if (dev) {
        gbm_device_destroy(dev);
        close(fd);
        return true;
      }
      close(fd);
    }
  }
  return false;
}

int BufferInfoMinigbm::OpenDrmNode() {
  if (drm_fd_ >= 0) return 0;
  const char* candidates[] = {
    "/dev/dri/renderD128",
    "/dev/dri/renderD129",
    "/dev/dri/card0"
  };
  for (const char* path : candidates) {
    int fd = TEMP_FAILURE_RETRY(open(path, O_RDWR | O_CLOEXEC));
    if (fd >= 0) {
      drm_fd_ = fd;
      return 0;
    }
  }
  return -ENODEV;
}

bool BufferInfoMinigbm::EnsureGbm() {
  if (gbm_) return true;
  if (OpenDrmNode() != 0) return false;
  gbm_ = gbm_create_device(drm_fd_);
  if (!gbm_) {
    close(drm_fd_);
    drm_fd_ = -1;
    return false;
  }
  return true;
}

bool BufferInfoMinigbm::ParseHandleMetadata(buffer_handle_t handle, BoInfo& out) {
  // First try gralloc4 metadata helpers; they work even without GraphicBufferMapper
  uint64_t w=0, h=0, s=0, mod=0;
  uint32_t fourcc=0;
  bool ok = true;
  if (getWidth(handle, &w) != OK) ok = false;
  if (ok && getHeight(handle, &h) != OK) ok = false;
  if (ok && getStride(handle, &s) != OK) ok = false;
  if (ok && getPixelFormatFourCC(handle, &fourcc) != OK) ok = false;
  if (ok) (void)getModifier(handle, &mod);

  if (ok) {
    out.width = static_cast<uint32_t>(w);
    out.height = static_cast<uint32_t>(h);
    out.stride = static_cast<uint32_t>(s);
    out.format = fourcc;
    out.modifier = mod;
    // FDs
    const native_handle_t* nh = reinterpret_cast<const native_handle_t*>(handle);
    out.fds.clear();
    for (int i = 0; i < nh->numFds; ++i) {
      if (nh->data[i] >= 0) out.fds.push_back(nh->data[i]);
    }
    return !out.fds.empty();
  }

  // Fallback: parse known minigbm/cros handle layout
  return TryParseCrosHandle(handle, out);
}

gbm_bo* BufferInfoMinigbm::ImportWithBoInfo(const BoInfo& info) {
  if (!gbm_) return nullptr;

  // Prefer modifier import if a modifier is present
  if (info.modifier != 0) {
    gbm_import_fd_modifier_data data = {};
    // Plane 0 only (extend if you need multiplanar)
    data.width = info.width;
    data.height = info.height;
    data.num_fds = std::min<size_t>(info.fds.size(), 1);
    data.fds[0] = (data.num_fds > 0) ? info.fds[0] : -1;
    data.modifier = info.modifier;
    data.format = info.format;
    data.strides[0] = info.stride;
    data.offsets[0] = 0;

    if (data.fds[0] >= 0) {
      return gbm_bo_import(gbm_, GBM_BO_IMPORT_FD_MODIFIER, &data, 0);
    }
  }

  // Fallback: single-FD import without modifier
  if (!info.fds.empty() && info.fds[0] >= 0) {
    gbm_import_fd_data data = {};
    data.fd = info.fds[0];
    data.width = info.width;
    data.height = info.height;
    data.stride = info.stride;
    data.format = info.format;
    return gbm_bo_import(gbm_, GBM_BO_IMPORT_FD, &data, 0);
  }

  return nullptr;
}

int BufferInfoMinigbm::ImportHandle(buffer_handle_t raw, buffer_handle_t* imported) {
  if (!raw || !imported) return -EINVAL;

  std::lock_guard<std::mutex> lock(mtx_);

  if (!EnsureGbm()) {
    ALOGE("BufferInfoMinigbm: failed to init gbm");
    return -ENODEV;
  }

  // If already cached, just “import” as pass-through
  auto it = cache_.find(raw);
  if (it != cache_.end()) {
    *imported = raw;
    return 0;
  }

  BoInfo info{};
  if (!ParseHandleMetadata(raw, info)) {
    ALOGE("BufferInfoMinigbm: failed to parse handle metadata");
    return -EINVAL;
  }

  gbm_bo* bo = ImportWithBoInfo(info);
  if (!bo) {
    ALOGE("BufferInfoMinigbm: gbm_bo_import failed");
    return -EINVAL;
  }

  CacheEntry entry;
  entry.bo = bo;
  entry.info = info;
  cache_.emplace(raw, std::move(entry));

  // Pass-through: the imported “handle” for upper layers remains the same buffer_handle_t
  *imported = raw;
  return 0;
}

void BufferInfoMinigbm::FreeHandle(buffer_handle_t handle) {
  if (!handle) return;
  std::lock_guard<std::mutex> lock(mtx_);
  auto it = cache_.find(handle);
  if (it != cache_.end()) {
    if (it->second.bo) {
      gbm_bo_destroy(it->second.bo);
      it->second.bo = nullptr;
    }
    cache_.erase(it);
  }
}

bool BufferInfoMinigbm::GetBufferInfo(buffer_handle_t handle, BufferInfo* out_info) {
  if (!handle || !out_info) return false;
  std::lock_guard<std::mutex> lock(mtx_);

  auto it = cache_.find(handle);
  if (it != cache_.end()) {
    // Serve from cache
    out_info->width    = it->second.info.width;
    out_info->height   = it->second.info.height;
    out_info->stride   = it->second.info.stride;
    out_info->format   = it->second.info.format;
    out_info->modifier = it->second.info.modifier;
    return true;
  }

  // Not imported yet — parse directly
  BoInfo info{};
  if (!ParseHandleMetadata(handle, info)) return false;
  out_info->width    = info.width;
  out_info->height   = info.height;
  out_info->stride   = info.stride;
  out_info->format   = info.format;
  out_info->modifier = info.modifier;
  return true;
}

bool BufferInfoMinigbm::GetFds(buffer_handle_t handle, std::vector<int>& out_fds) {
  if (!handle) return false;
  std::lock_guard<std::mutex> lock(mtx_);

  auto it = cache_.find(handle);
  if (it != cache_.end()) {
    out_fds = it->second.info.fds;
    return !out_fds.empty();
  }

  const native_handle_t* nh = reinterpret_cast<const native_handle_t*>(handle);
  out_fds.clear();
  for (int i = 0; i < nh->numFds; ++i) {
    int fd = nh->data[i];
    if (fd >= 0) out_fds.push_back(fd);
  }
  return !out_fds.empty();
}

bool BufferInfoMinigbm::GetBoInfo(buffer_handle_t handle, BoInfo& out) {
  std::lock_guard<std::mutex> lock(mtx_);

  auto it = cache_.find(handle);
  if (it != cache_.end()) {
    out = it->second.info;
    return true;
  }

  // Not imported/cached — parse directly
  return ParseHandleMetadata(handle, out);
}

} // namespace android
