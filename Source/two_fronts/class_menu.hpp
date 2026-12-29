// Adapted from DevX – Helys Engine (Dryadelder, 2026), 4ba8a81d52df9dc96640c352087b10c37b67ef72.
// HELYS modifications: explicit activation gate until native Marine integration.
#pragma once
#include <cstddef>
#include <cstdint>

namespace devilution::two_fronts {
enum class ClassGroup : uint8_t { Diablo, Hellfire, Helys };
// This is a source-stage gate, not a user toggle. Each field changes only
// after the corresponding native integration and tests actually pass.
struct MarineReadiness {
    bool registry;
    bool classRuntime;
    bool starterInventory;
    bool combat;
    bool versionedSaves;
    bool headlessQa;
    constexpr bool Ready() const { return registry && classRuntime && starterInventory && combat && versionedSaves && headlessQa; }
};
inline constexpr MarineReadiness MarineNativeReadiness {false,false,false,false,false,false};
constexpr bool NativeClassLoadAllowed(std::size_t id, std::size_t loadedClasses, bool spawn, bool multi, bool vanilla, bool marineReady)
{
    return id < loadedClasses && (id < 6 || (id == 6 && marineReady && !spawn && !multi && !vanilla));
}
constexpr ClassGroup GroupForClass(std::size_t id)
{
    return id < 3 ? ClassGroup::Diablo : id < 6 ? ClassGroup::Hellfire : ClassGroup::Helys;
}
constexpr bool ClassAvailable(std::size_t id, bool hellfire, bool spawn, bool multi, bool vanilla, bool marineReady)
{
    return id < 3 || (id < 6 ? hellfire && !spawn : id == 6 && marineReady && !spawn && !multi && !vanilla);
}
} // namespace devilution::two_fronts
