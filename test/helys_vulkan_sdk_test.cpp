// Syntax and fake-dispatch tests; requires Vulkan SDK headers, no real device.
#include "device_context.hpp"
#include "memory_upload.hpp"
#include "native_swapchain.hpp"
#include <cassert>
#include <iostream>
using namespace devilution::helys::vulkan;
namespace {
uint8_t storage[16]{};
unsigned maps=0,unmaps=0,flushes=0;
bool failFlush=false;
VKAPI_ATTR VkResult VKAPI_CALL Map(VkDevice,VkDeviceMemory,VkDeviceSize,VkDeviceSize,VkMemoryMapFlags,void **p)
{ ++maps; *p=storage; return VK_SUCCESS; }
VKAPI_ATTR void VKAPI_CALL Unmap(VkDevice,VkDeviceMemory) { ++unmaps; }
VKAPI_ATTR VkResult VKAPI_CALL Flush(VkDevice,uint32_t count,const VkMappedMemoryRange *r)
{ ++flushes; assert(count==1&&r->offset==0&&r->size==VK_WHOLE_SIZE); return failFlush?VK_ERROR_DEVICE_LOST:VK_SUCCESS; }
}
int main()
{
    DeviceContext unopened;
    assert(!unopened.Instance()&&!unopened.Device()&&!unopened.Queue());
    unopened.Close();
    ResourceDispatch d{};
    d.device=reinterpret_cast<VkDevice>(uintptr_t(1));
    VkDeviceMemory mem{};
    // Obtain a non-null opaque fake handle without assuming pointer/integer ABI.
    static_assert(sizeof(mem)<=sizeof(uint64_t));
    uint64_t fake=1; std::memcpy(&mem,&fake,sizeof(mem));
    d.map=Map; d.unmap=Unmap; d.flush=Flush;
    const uint8_t data[]={1,2,3,4,5,6};
    auto visible=VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT;
    assert(d.UploadRanges(mem,16,visible,data,6,{{0,2},{4,2}},3)==4);
    assert(storage[3]==1&&storage[4]==2&&storage[7]==5&&storage[8]==6&&storage[5]==0);
    assert(maps==1&&unmaps==1&&flushes==1);
    assert(d.UploadRanges(mem,16,visible|VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,data,6,{{0,6}})==6);
    assert(maps==2&&unmaps==2&&flushes==1);
    try { d.UploadRanges(mem,16,visible,data,6,{{1,6}}); assert(false); }
    catch(const std::out_of_range&) {}
    assert(maps==2&&unmaps==2);
    failFlush=true;
    try { d.UploadRanges(mem,16,visible,data,6,{{0,1}}); assert(false); }
    catch(const std::runtime_error&) {}
    assert(maps==3&&unmaps==3&&flushes==2);
    std::cout<<"Vulkan SDK host fake-dispatch PASS (no physical GPU)\n";
}
