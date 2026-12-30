// Adapted from DevX – Helys Engine (Dryadelder, 2026), 4ba8a81d52df9dc96640c352087b10c37b67ef72.
// HELYS modifications: base gameplay activation separated from final release evidence.
#pragma once
#include <cstddef>
#include <cstdint>

namespace devilution::two_fronts {
enum class ClassGroup : uint8_t { Diablo, Hellfire, Helys };
// Development playability is independent of future RPG features and release QA.
// These flags describe source wiring, not a claim of device verification.
struct MarineReadiness {
    bool registry;
    bool classRuntime;
    bool starterInventory;
    bool combat;
    bool versionedSaves;
    bool headlessQa;
    bool packedAndFullBaseSaves;
    constexpr bool Playable() const { return registry && classRuntime && starterInventory && combat && packedAndFullBaseSaves; }
    constexpr bool Ready() const { return Playable() && versionedSaves && headlessQa; }
};
inline constexpr MarineReadiness MarineNativeReadiness {true,true,true,true,false,false,true};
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
