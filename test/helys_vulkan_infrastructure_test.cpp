#include "presentation_contract.hpp"
#include "resource_policy.hpp"
#include "readback_policy.hpp"
#include "loader.hpp"
#include <cassert>
#include <iostream>
using namespace devilution::helys::vulkan;
template<class F> void Throws(F f) { bool thrown=false; try { f(); } catch(const std::exception&) { thrown=true; } assert(thrown); }
int main()
{
    auto r=DirectPresentationRect(1920,1080,640,480,false);
    assert(r.x==240 && r.y==0 && r.w==1440 && r.h==1080);
    r=DirectPresentationRect(1920,1080,640,480,true);
    assert(r.x==320 && r.y==60 && r.w==1280 && r.h==960);
    Throws([]{DirectPresentationRect(0,1,1,1,false);});
    assert(DirectRgba(1,2,3,4)==0x04030201U);
    assert(DirectPremultiply(255,128,64,128)==0x80204080U);
    assert(DirectPremultiply(255,128,64,0)==0);
    RendererFrameState state;
    assert(state.Observe(RenderRequest::Vulkan,false,true).route==RenderRoute::VulkanUnported);
    assert(state.Observe(RenderRequest::Vulkan,true,false).startedWait);
    assert(!state.Observe(RenderRequest::Vulkan,true,false).startedWait);
    assert(state.Observe(RenderRequest::Vulkan,true,true).resumedDirect);
    state.MarkFailed();
    assert(state.Observe(RenderRequest::Vulkan,true,true).route==RenderRoute::VulkanRetry);
    state.Retry();
    assert(state.Observe(RenderRequest::Vulkan,true,true).route==RenderRoute::VulkanDirect);
    assert(state.Observe(RenderRequest::Cpu,true,true).route==RenderRoute::CpuManual);
    assert(BufferHeadroom(8,4,10)==10);
    assert(BufferHeadroom(2,8,16)==8);
    assert(BufferHeadroom(UINT64_MAX,0,UINT64_MAX)==UINT64_MAX);
    Throws([]{BufferHeadroom(10,11,10);});
    uint32_t flags[]={1,3,7};
    assert(SelectMemoryType(7,3,flags,1,2)==1);
    assert(SelectMemoryType(1,3,flags,1,2)==0);
    Throws([&]{SelectMemoryType(1,3,flags,2,0);});
    assert(SelectReadbackMemoryType(7,3,flags,1,2,4)==2);
    assert(SelectReadbackMemoryType(3,3,flags,1,2,4)==1);
    std::vector<uint8_t> a(16,0),b=a;
    assert(DirtyRanges(a.data(),a.size(),b,0,0,4).empty());
    a[1]=7;a[5]=8;a[13]=9;
    auto d=DirtyRanges(a.data(),a.size(),b,0,0,4);
    assert(d.size()==2 && d[0].offset==0 && d[0].size==8 && d[1].offset==12 && d[1].size==4);
    d=DirtyRanges(a.data(),a.size(),b,4,8,4);
    assert(d.size()==2 && d[0].size==4 && d[1].offset==12);
    d=DirtyRanges(a.data(),a.size(),{},0,0,4);
    assert(d.size()==1 && d[0].size==16);
    Throws([&]{DirtyRanges(a.data(),a.size(),b,0,0,0);});
    Throws([&]{DirtyRanges(a.data(),a.size(),{},4,8,4);});
    assert(TimestampMilliseconds(250,4,8,1000000)==10);
    assert(TimestampMilliseconds(UINT64_MAX,0,64,1000000)==1);
    Throws([]{TimestampMilliseconds(0,1,0,1);});
    Loader loader;
    const bool present=loader.Open();
    if(present) {
        assert(loader.Symbol<void(*)()>("vkGetInstanceProcAddr"));
        assert(!loader.Symbol<void(*)()>("helys_nonexistent_test_symbol"));
        assert(loader.Open());
    }
    loader.Close();
    assert(!loader.IsOpen() && !loader.Symbol<void(*)()>("vkGetInstanceProcAddr"));
    std::cout << "Portable Vulkan infrastructure PASS; loader " << (present?"present":"unavailable (valid fallback)") << '\n';
}
