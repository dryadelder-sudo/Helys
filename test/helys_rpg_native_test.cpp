// CPU-only integration test. No original MPQ, dungeon, graphics or renderer.
#include <cstdlib>
#include <iostream>

#include "engine/assets.hpp"
#include "game_mode.hpp"
#include "headless_mode.hpp"
#include "items.h"
#include "pack.h"
#include "player.h"
#include "tables/itemdat.h"
#include "tables/playerdat.hpp"
#include "tables/spelldat.h"

using namespace devilution;
using namespace devilution::two_fronts::rpg;

static void Require(bool result, const char *description)
{
    if (!result) {
        std::cerr << "FAIL: " << description << '\n';
        std::exit(1);
    }
}

int main()
{
    HeadlessMode = true; // Disable error dialogs only.
    gbVanilla = gbIsSpawn = gbIsMultiplayer = gbIsHellfire = false;
    LoadCoreArchives();
    LoadSpellData();
    LoadPlayerDataFiles();
    LoadItemData();
    Players.resize(2);
    MyPlayer = &Players[0];
    Player &player = Players[1];
    player._pClass = HeroClass::Warrior;
    player.setLevel(1); // Not the current active level: no graphics or vision initialization.
    player.setCharacterLevel(1);
    player._pBaseStr = player._pStrength = 30;
    player._pBaseDex = player._pDexterity = 20;
    player._pBaseMag = player._pMagic = 10;
    player._pBaseVit = player._pVitality = 25;
    player.SetResourceValues({3200,6400,3200,6400,640,1280,640,1280});
    player._pExperience = 5000000000ULL;
    player.helysDefense.cooldownMs = 43210;
    const auto item = ItemMappingIdsToIndices.find(20024);
    Require(item != ItemMappingIdsToIndices.end(), "Bottle mapping is loaded");
    InitializeItem(player.SpdList[0], static_cast<_item_indexes>(item->second));
    player.SpdList[0]._iSeed = 123456;
    Require(player.HasInfiniteBottle(),"native Bottle recognition");
    Require(player.DepositInfiniteBottle(6000000000LL),"wide Bottle deposit");

    PlayerPack packed{};
    PackPlayer(packed,player);
    UnPackPlayer(packed,player);
    Require(player._pExperience == 5000000000ULL,"wide XP native roundtrip");
    Require(player.infiniteBottleEnergy == 6000000000LL,"wide Bottle native roundtrip");
    Require(player.HasInfiniteBottle(),"Bottle item native roundtrip");
    Require(player.helysDefense.cooldownMs == 43210,"defense cooldown native roundtrip");
    Require(player.GetResourceValues() == ResourceValues{3200,6400,3200,6400,640,1280,640,1280},"base/current pool native roundtrip");
    player.UseInfiniteBottle();
    Require(player._pHitPoints==6400 && player._pMana==1280,"native Bottle fills both pools");
    Require(player.infiniteBottleEnergy==6000000000LL-3840,"native Bottle exact debit");
    PackPlayer(packed,player);
    packed.reserved3[3]=3; // Older wide hero has no defense record.
    UnPackPlayer(packed,player);
    Require(player.helysDefense.cooldownMs==0 && player.infiniteBottleEnergy==6000000000LL-3840,"v3 migration");
    std::cout << "HELYS RPG native packed hero + Bottle roundtrip PASS\n";
}
