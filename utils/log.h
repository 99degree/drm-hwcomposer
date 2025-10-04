/*
 * Copyright (C) 2022 The Android Open Source Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#pragma once

#if defined(ANDROID) || defined(__ANDROID_MIN_SDK_VERSION__) && __ANDROID_MIN_SDK_VERSION__ > 30
#include <log/log.h>
#else
#include <cinttypes>
#include <cstdio>

// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#ifndef ALOGE
#define ALOGE(args...) printf("ERR: " args)
#endif
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#ifndef ALOGW
#define ALOGW(args...) printf("WARN: " args)
#endif
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#ifndef ALOGI
#define ALOGI(args...) printf("INFO: " args)
#endif
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#ifndef ALOGD
#define ALOGD(args...) printf("DBG:" args)
#endif
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#ifndef ALOGV
#define ALOGV(args...) printf("VERBOSE: " args)
#endif
#ifndef ALOGE_IF
#define ALOGE_IF(arg, args...) do { if (arg) printf("ERR: " args); } while (0)
#endif
#ifndef ALOGW_IF
#define ALOGW_IF(arg, args...) do { if (arg) printf("WARN: " args); } while (0)
#endif
#endif
