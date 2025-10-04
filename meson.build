project(
    'drm_hwcomposer',
    ['c', 'cpp'],
    version : '3',
    license : 'APACHE-2.0',
    meson_version : '>= 0.56',
    default_options : ['buildtype=debugoptimized', 'b_ndebug=if-release', 'c_std=c11', 'cpp_std=c++17', 'cpp_rtti=false']
)

subproject('libdrm')

inc_include = [include_directories('.')]

src_common = files(
    'compositor/DrmKmsPlan.cpp',
    'compositor/FlatteningController.cpp',
    'backend/BackendManager.cpp',
    'backend/Backend.cpp',
    'backend/BackendClient.cpp',
    'hwc/HwcDisplayConfigs.cpp',
    'hwc/HwcDisplay.cpp',
    'hwc/HwcLayer.cpp',
    'stats/CompositionStats.cpp',
    'stats/CompositionStatsAtomReporter.cpp',
    'stats/CompositionStatsPoller.cpp',
    'utils/fd.cpp',
    'utils/LibdisplayEdidWrapper.cpp',
    'utils/properties.cpp',
)

srcs_hwc2_device = [
    'hwc2_device/hwc2_device.cpp',
    'hwc2_device/DrmHwcTwo.cpp',
]

deps = []

if false
# introduct android_stub to tackle below
deps = [
    dependency('base'),
    dependency('cutils'),
    dependency('drm'),
    dependency('hardware'),
    dependency('hidlbase'),
    dependency('log'),
    dependency('sync'),
    dependency('ui'),
    dependency('utils'),
    dependency('aidlcommonsupport'),
    dependency('android.hardware.graphics.composer@2.1-resources'),
    dependency('android.hardware.graphics.composer@2.2-resources'),
]
endif

android_sdk_version = get_option('android_sdk_version')
message('ANDROID_SDK_VERSION = ' + android_sdk_version)

common_cpp_flags = [
    '-DUSE_IMAPPER4_METADATA_API',
    '-D__ANDROID_API__=' + android_sdk_version,
]

if true
common_cpp_flags += [
 '-D__NR_memfd_create',
 '-DHAS_DMABUF_SYSTEM_HEAP',
 '-D_LIBCPP___CONFIG_SITE',
 '-D_LIBCPP_ABI_VERSION=1',
 '-D_LIBCPP_HAS_NO_VENDOR_AVAILABILITY_ANNOTATIONS',
 '-D_LIBCPP_HAS_NO_STD_MODULES',
 '-D_LIBCPP_HAS_NO_TIME_ZONE_DATABASE',
 '-D_LIBCPP_PSTL_CPU_BACKEND_THREAD',
 '-D_LIBCPP_HARDENING_MODE_DEFAULT=2',
 '-D_LIBCPP_ABI_NAMESPACE=__1',
 #'-D__ANDROID_API__=34',
 '-D__ANDROID__',
 '-D__ANDROID_MIN_SDK_VERSION__=34',
 '-DANDROID_API_LEVEL=34',
]
endif

libdrm_dep = dependency(
  'libdrm',
  version: '>=2.4.100',
  required: true,
  fallback: ['libdrm', 'libdrm_dep'],
  static: true
)

# Start with any existing deps
deps += [libdrm_dep]

dep_libdisplay_info = dependency('display_info', required : false)
if dep_libdisplay_info.found()
  common_cpp_flags += '-DHAS_LIBDISPLAY_INFO'
  deps += dep_libdisplay_info
endif

hwc2_cpp_flags = [
    '-DHWC2_INCLUDE_STRINGIFICATION',
    '-DHWC2_USE_CPP11',
]

subdir('android_stub')
subdir('drm')
subdir('bufferinfo')

drmhwc_common = static_library(
    'drm_hwcomposer_common',
    src_common,
# TODO remove hwc2 flags from common code (backends needs rework)
    cpp_args : common_cpp_flags + hwc2_cpp_flags,
    dependencies : deps,
    include_directories: inc_include,
)

subdir('hwc2_device')
subdir('hwc3')
