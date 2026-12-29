// Adapted from DevX – Helys Engine (Dryadelder, 2026), archived source 33bbba1d7406d0711524e200b9f7a58177716614.
// HELYS modifications: isolate GPU infrastructure from legacy world/renderer. See NOTICE.md.
#pragma once
#include "loader.hpp"
#include "vk_common.hpp"
#include <vector>

namespace devilution::helys::vulkan {
// Device/instance portion of the old Probe. No geometry, shader, window or
// scene dependencies. Caller creates surface between OpenInstance/OpenDevice,
// explicitly selects a graphics+present queue, and destroys surface/resources
// before closing this context. Never copy or move ownership.
class DeviceContext {
public:
    DeviceContext()=default;
    DeviceContext(const DeviceContext&)=delete;
    DeviceContext& operator=(const DeviceContext&)=delete;
    ~DeviceContext() { Close(); }

    void OpenInstance(const std::vector<const char*> &extensions)
    {
        if(instance_) throw std::logic_error("Instance already created");
        if(!loader_.Open()) throw std::runtime_error("Vulkan loader unavailable");
        getInstance_=loader_.Symbol<PFN_vkGetInstanceProcAddr>("vkGetInstanceProcAddr");
        Require(getInstance_,"vkGetInstanceProcAddr");
        auto create=reinterpret_cast<PFN_vkCreateInstance>(getInstance_(VK_NULL_HANDLE,"vkCreateInstance"));
        Require(create,"vkCreateInstance");
        VkApplicationInfo app{};
        app.sType=VK_STRUCTURE_TYPE_APPLICATION_INFO;
        app.pApplicationName="HELYS";
        app.apiVersion=VK_API_VERSION_1_0;
        VkInstanceCreateInfo ci{};
        ci.sType=VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
        ci.pApplicationInfo=&app;
        ci.enabledExtensionCount=static_cast<uint32_t>(extensions.size());
        ci.ppEnabledExtensionNames=extensions.data();
        Check(create(&ci,nullptr,&instance_),"create instance");
        destroyInstance_=InstanceFunction<PFN_vkDestroyInstance>("vkDestroyInstance");
    }
    template<class T> T InstanceFunction(const char *name) const
    {
        if(!instance_ || !getInstance_) throw std::logic_error("Vulkan instance unavailable");
        auto result=reinterpret_cast<T>(getInstance_(instance_,name)); Require(result,name); return result;
    }
    template<class T> T DeviceFunction(const char *name) const
    {
        if(!device_ || !getDevice_) throw std::logic_error("Vulkan device unavailable");
        auto result=reinterpret_cast<T>(getDevice_(device_,name)); Require(result,name); return result;
    }
    void OpenDevice(VkPhysicalDevice physical,uint32_t family,const std::vector<const char*> &extensions)
    {
        if(device_ || !physical) throw std::logic_error("Invalid device creation state");
        auto getFamilies=InstanceFunction<PFN_vkGetPhysicalDeviceQueueFamilyProperties>("vkGetPhysicalDeviceQueueFamilyProperties");
        uint32_t count=0; getFamilies(physical,&count,nullptr);
        std::vector<VkQueueFamilyProperties> families(count);
        getFamilies(physical,&count,families.data());
        if(family>=count || !families[family].queueCount || !(families[family].queueFlags&VK_QUEUE_GRAPHICS_BIT))
            throw std::invalid_argument("Invalid graphics queue family");
        getDevice_=InstanceFunction<PFN_vkGetDeviceProcAddr>("vkGetDeviceProcAddr");
        auto create=InstanceFunction<PFN_vkCreateDevice>("vkCreateDevice");
        float priority=1.0f;
        VkDeviceQueueCreateInfo q{}; q.sType=VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
        q.queueFamilyIndex=family; q.queueCount=1; q.pQueuePriorities=&priority;
        VkDeviceCreateInfo ci{}; ci.sType=VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
        ci.queueCreateInfoCount=1; ci.pQueueCreateInfos=&q;
        ci.enabledExtensionCount=static_cast<uint32_t>(extensions.size());
        ci.ppEnabledExtensionNames=extensions.data();
        Check(create(physical,&ci,nullptr,&device_),"create device");
        destroyDevice_=DeviceFunction<PFN_vkDestroyDevice>("vkDestroyDevice");
        waitIdle_=DeviceFunction<PFN_vkDeviceWaitIdle>("vkDeviceWaitIdle");
        auto getQueue=DeviceFunction<PFN_vkGetDeviceQueue>("vkGetDeviceQueue");
        getQueue(device_,family,0,&queue_);
    }
    void Close() noexcept
    {
        if(device_) {
            if(waitIdle_) waitIdle_(device_);
            if(destroyDevice_) destroyDevice_(device_,nullptr);
        }
        if(instance_ && destroyInstance_) destroyInstance_(instance_,nullptr);
        queue_=VK_NULL_HANDLE; device_=VK_NULL_HANDLE; instance_=VK_NULL_HANDLE;
        getDevice_=nullptr; getInstance_=nullptr; destroyDevice_=nullptr;
        destroyInstance_=nullptr; waitIdle_=nullptr;
        loader_.Close();
    }
    VkInstance Instance() const noexcept { return instance_; }
    VkDevice Device() const noexcept { return device_; }
    VkQueue Queue() const noexcept { return queue_; }
    PFN_vkGetInstanceProcAddr GetInstanceProc() const noexcept { return getInstance_; }
    PFN_vkGetDeviceProcAddr GetDeviceProc() const noexcept { return getDevice_; }
private:
    Loader loader_;
    PFN_vkGetInstanceProcAddr getInstance_=nullptr;
    PFN_vkGetDeviceProcAddr getDevice_=nullptr;
    PFN_vkDestroyInstance destroyInstance_=nullptr;
    PFN_vkDestroyDevice destroyDevice_=nullptr;
    PFN_vkDeviceWaitIdle waitIdle_=nullptr;
    VkInstance instance_=VK_NULL_HANDLE;
    VkDevice device_=VK_NULL_HANDLE;
    VkQueue queue_=VK_NULL_HANDLE;
};
} // namespace devilution::helys::vulkan
