// Adapted from DevX – Helys Engine (Dryadelder, 2026), archived source 33bbba1d7406d0711524e200b9f7a58177716614.
// HELYS modifications: isolate GPU infrastructure from legacy world/renderer. See NOTICE.md.
#pragma once
#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <dlfcn.h>
#endif
#include <stdexcept>

namespace devilution::helys::vulkan {
// No Vulkan headers needed here: actual caller requests a typed PFN.
// Keep library alive until all Vulkan objects and dispatch tables are destroyed.
class Loader {
public:
    Loader()=default;
    Loader(const Loader&)=delete;
    Loader& operator=(const Loader&)=delete;
    ~Loader() { Close(); }
    bool Open() noexcept
    {
        if (handle_) return true;
#if defined(_WIN32)
        handle_=LoadLibraryW(L"vulkan-1.dll");
#elif defined(__ANDROID__)
        handle_=dlopen("libvulkan.so",RTLD_NOW|RTLD_LOCAL);
#else
        handle_=dlopen("libvulkan.so.1",RTLD_NOW|RTLD_LOCAL);
        if (!handle_) handle_=dlopen("libvulkan.so",RTLD_NOW|RTLD_LOCAL);
#endif
        if (!Symbol<void(*)()>("vkGetInstanceProcAddr")) { Close(); return false; }
        return true;
    }
    template<class Function> Function Symbol(const char *name) const noexcept
    {
        if (!handle_ || !name) return nullptr;
#if defined(_WIN32)
        return reinterpret_cast<Function>(GetProcAddress(handle_,name));
#else
        return reinterpret_cast<Function>(dlsym(handle_,name));
#endif
    }
    void Close() noexcept
    {
        if (!handle_) return;
#if defined(_WIN32)
        FreeLibrary(handle_);
#else
        dlclose(handle_);
#endif
        handle_=nullptr;
    }
    bool IsOpen() const noexcept { return handle_!=nullptr; }
private:
#if defined(_WIN32)
    HMODULE handle_=nullptr;
#else
    void *handle_=nullptr;
#endif
};
} // namespace devilution::helys::vulkan
