// Adapted from DevX – Helys Engine (Dryadelder, 2026), archived source 33bbba1d7406d0711524e200b9f7a58177716614.
// HELYS modifications: isolate GPU infrastructure from legacy world/renderer. See NOTICE.md.
#pragma once
// Isolated candidate: requires Vulkan SDK headers; not included by existing HELYS targets.
#ifndef VK_NO_PROTOTYPES
#define VK_NO_PROTOTYPES
#endif
#if defined(__ANDROID__)
#ifndef VK_USE_PLATFORM_ANDROID_KHR
#define VK_USE_PLATFORM_ANDROID_KHR
#endif
#include <android/native_window.h>
#elif defined(_WIN32)
#ifndef VK_USE_PLATFORM_WIN32_KHR
#define VK_USE_PLATFORM_WIN32_KHR
#endif
#include "loader.hpp"
#endif
#include <vulkan/vulkan.h>
#include <stdexcept>
#include <string>

namespace devilution::helys::vulkan {
inline void Check(VkResult result,const char *stage)
{
    if(result!=VK_SUCCESS) throw std::runtime_error(std::string(stage)+": VkResult "+std::to_string(int(result)));
}
template<class T> void Require(T ptr,const char *name)
{
    if(!ptr) throw std::runtime_error(std::string("Missing ")+name);
}
} // namespace devilution::helys::vulkan
