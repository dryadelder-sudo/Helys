// Adapted from DevX – Helys Engine (Dryadelder, 2026), archived source 33bbba1d7406d0711524e200b9f7a58177716614.
// HELYS modifications: isolate GPU infrastructure from legacy world/renderer. See NOTICE.md.
#pragma once
#include "vk_common.hpp"
#include "resource_policy.hpp"
#include <cstddef>
#include <cstring>

namespace devilution::helys::vulkan {
// Old Probe::Allocate, Shader and UploadRanges, independent of world/materials.
// The device is borrowed. Caller owns allocations/modules and must ensure
// exclusive access, synchronization, image layout and resource lifetimes.
struct ResourceDispatch {
    VkDevice device=VK_NULL_HANDLE;
    PFN_vkAllocateMemory allocate=nullptr;
    PFN_vkCreateShaderModule createShader=nullptr;
    PFN_vkMapMemory map=nullptr;
    PFN_vkUnmapMemory unmap=nullptr;
    PFN_vkFlushMappedMemoryRanges flush=nullptr;

    VkDeviceMemory Allocate(const VkMemoryRequirements &requirements,uint32_t type) const
    {
        Require(allocate,"vkAllocateMemory");
        if(!device || !requirements.size || type>=32 || !(requirements.memoryTypeBits&(uint32_t(1)<<type)))
            throw std::invalid_argument("Invalid Vulkan memory allocation request");
        VkMemoryAllocateInfo ai{};
        ai.sType=VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
        ai.allocationSize=requirements.size; ai.memoryTypeIndex=type;
        VkDeviceMemory memory=VK_NULL_HANDLE;
        Check(allocate(device,&ai,nullptr,&memory),"allocate memory");
        return memory;
    }
    VkShaderModule Shader(const uint32_t *words,std::size_t bytes) const
    {
        Require(createShader,"vkCreateShaderModule");
        if(!device || !words || bytes<20 || bytes%4 || words[0]!=0x07230203U)
            throw std::invalid_argument("Invalid SPIR-V module");
        VkShaderModuleCreateInfo ci{};
        ci.sType=VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
        ci.codeSize=bytes; ci.pCode=words;
        VkShaderModule module=VK_NULL_HANDLE;
        Check(createShader(device,&ci,nullptr,&module),"create shader");
        return module;
    }
    // Whole allocation mapped/flushed only when necessary. Bounds and sorted,
    // nonoverlapping ranges checked before mapping. Never update shadow on fail.
    std::size_t UploadRanges(VkDeviceMemory memory,VkDeviceSize allocationBytes,
        VkMemoryPropertyFlags properties,const void *source,std::size_t bytes,
        const std::vector<BufferRange> &ranges,std::size_t destination=0) const
    {
        if(ranges.empty()) return 0;
        Require(map,"vkMapMemory"); Require(unmap,"vkUnmapMemory");
        if(!device||!memory||!source||!(properties&VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT))
            throw std::invalid_argument("Invalid Vulkan upload");
        if(destination>allocationBytes || bytes>allocationBytes-destination ||
            bytes>SIZE_MAX-destination)
            throw std::out_of_range("Upload exceeds allocation");
        std::size_t uploaded=0,previousEnd=0;
        for(auto range:ranges) {
            if(!range.size || range.offset<previousEnd || range.offset>bytes || range.size>bytes-range.offset)
                throw std::out_of_range("Invalid upload range");
            previousEnd=range.offset+range.size; uploaded+=range.size;
        }
        const bool coherent=bool(properties&VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
        if(!coherent) Require(flush,"vkFlushMappedMemoryRanges");
        void *mapped=nullptr;
        Check(map(device,memory,0,VK_WHOLE_SIZE,0,&mapped),"map upload");
        if(!mapped) { unmap(device,memory); throw std::runtime_error("Null upload mapping"); }
        const auto *pixels=static_cast<const uint8_t*>(source);
        for(auto range:ranges)
            std::memcpy(static_cast<uint8_t*>(mapped)+destination+range.offset,pixels+range.offset,range.size);
        VkResult flushed=VK_SUCCESS;
        if(!coherent) {
            VkMappedMemoryRange r{}; r.sType=VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE;
            r.memory=memory; r.size=VK_WHOLE_SIZE;
            flushed=flush(device,1,&r);
        }
        unmap(device,memory);
        Check(flushed,"flush upload");
        return uploaded;
    }
};
} // namespace devilution::helys::vulkan
