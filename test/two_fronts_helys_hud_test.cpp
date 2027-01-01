#include "two_fronts/helys_hud.hpp"
#include "two_fronts/native_binding_plan.hpp"
#include <cassert>
int main()
{
    using namespace devilution::two_fronts;
    for (int base = 20000; base < 20024; ++base) {
        const int mapping = SelectNativeUniqueMapping(base, UniqueSeries::SuperRare);
        if (mapping != -1) assert(hud::IsGodlikeMapping(mapping));
        assert(!hud::IsGodlikeMapping(SelectNativeUniqueMapping(base, UniqueSeries::Standard)));
    }
    for (const int mapping : hud::GodlikeMappings) {
        int count = 0;
        for (int base = 20000; base < 20024; ++base)
            count += SelectNativeUniqueMapping(base, UniqueSeries::SuperRare) == mapping;
        assert(count == 1);
    }
    assert(hud::GodlikeMappings.size() == 20);
    assert(!hud::IsGodlikeMapping(21036));
    for (int step = 10; step <= 50; ++step)
        assert(hud::StepAt(78 + hud::TrackPosition(step, 201), 78, 201) == step);
    assert(hud::StepAt(-100, 78, 201) == 10);
    assert(hud::StepAt(500, 78, 201) == 50);
}
