// CPU-only integration test. No original MPQ, dungeon, graphics or renderer.
#include <cstdlib>
#include <filesystem>
#include <string>
#include <iostream>

#include "engine/assets.hpp"
#include "controls/plrctrls.h"
#include "game_mode.hpp"
#include "headless_mode.hpp"
#include "items.h"
#include "menu.h"
#include "nthread.h"
#include "loadsave.h"
#include "pfile.h"
#include "utils/paths.h"
#include "pack.h"
#include "options.h"
#include "spells.h"
#include "player.h"
#include "tables/itemdat.h"
#include "tables/misdat.h"
#include "tables/playerdat.hpp"
#include "tables/spelldat.h"
#include "two_fronts/sono_laser.hpp"

using namespace devilution;
using namespace devilution::two_fronts::rpg;

static void Require(bool result, const char *description)
{
    if (!result) {
        std::cerr << "FAIL: " << description << '\n';
        std::exit(1);
    }
}

int main(int argc, char **argv)
{
    std::cout << std::unitbuf; // Flush checkpoints even if a native call faults.
    std::cout << "[QA] begin isolated native RPG test\n";
    Require(argc==2,"pass a new isolated temporary save directory");
    const std::filesystem::path saveDir(argv[1]);
    Require(std::filesystem::is_directory(saveDir) && std::filesystem::is_empty(saveDir),"save directory exists and is empty");
    HeadlessMode = true; // Disable error dialogs only.
    // Marine cast animation distributes only the prefix before its action.
    // The full FPS animation fraction must remain valid in later frames.
    AnimationInfo castAnimation{};
    castAnimation.setNewAnimation(std::nullopt,6,1,AnimationDistributionFlags::ProcessAnimationPending,0,3);
    for (int tick=0;tick<5;++tick) {
        castAnimation.processAnimation();
        for (auto part:{0,64,127}) {
            ProgressToNextGameTick=static_cast<uint8_t>(part);
            const auto progress=castAnimation.getAnimationProgress();
            Require(progress<=128,"cast progress is bounded at 100 percent");
            if (castAnimation.currentFrame>=2)
                Require(progress==(castAnimation.currentFrame*128+part)/6,"post-action animation follows native frame clock");
        }
    }
    ProgressToNextGameTick=0;
    std::cout << "[QA] Marine cast animation progress PASS\n";
    gbVanilla = gbIsSpawn = gbIsMultiplayer = gbIsHellfire = false;
    std::cout << "[QA] load core archives\n";
    LoadCoreArchives();
    std::cout << "[QA] load spell data\n";
    LoadSpellData();
    std::cout << "[QA] load missile metadata\n";
    LoadMissileData(); // Real game startup prerequisite; no sprite loading in headless mode.
    std::cout << "[QA] load player data\n";
    LoadPlayerDataFiles();
    std::cout << "[QA] load item data\n";
    LoadItemData();
    std::cout << "[QA] native loaded firearms damage: all fifteen variants\n";
    for (unsigned id=0;id<two_fronts::WeaponCount;++id) {
        const auto mapping=ItemMappingIdsToIndices.find(20000+id);
        Require(mapping!=ItemMappingIdsToIndices.end(),"firearm mapping present");
        Item gun;
        InitializeItem(gun,static_cast<_item_indexes>(mapping->second));
        const auto *definition=two_fronts::FindFirearm(static_cast<two_fronts::StarterItem>(id));
        Require(definition!=nullptr && gun._iMinDam==definition->minDamage && gun._iMaxDam==definition->maxDamage,"loaded base firearm matches agreed registry damage");
    }
    std::cout << "[QA] initialize player fixtures\n";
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

    // Real game initialization and CastSpell (no isolated imitation of the skill).
    std::cout << "[QA] all seven class innate skills and Ultimate Sacrifice\n";
    Require(GetNumPlayerClasses()==7,"seven class tables loaded");
    Require(IsValidSpell(SpellID::UltimateSacrifice),"sacrifice spell metadata loaded in Diablo assets");
    Player &fixture=Players[1];
    Player savedFixture=std::move(fixture);
    for (unsigned id=0;id<7;++id) {
        fixture={}; fixture._pClass=static_cast<HeroClass>(id);
        fixture.setCharacterLevel(1); fixture.setLevel(1);
        Require(!fixture.isOnActiveLevel(),"isolated innate test is outside active level");
        InitPlayer(fixture,false);
        for (auto spell:{SpellID::Identify,SpellID::Teleport,SpellID::Telekinesis,SpellID::TownPortal,SpellID::UltimateSacrifice})
            Require((fixture._pAblSpells & GetSpellBitmask(spell))!=0,"shared innate present");
        for (auto spell:{SpellID::Teleport,SpellID::Telekinesis,SpellID::TownPortal})
            Require(fixture.GetSpellLevel(spell,SpellType::Skill)==15,"shared utility level 15");
        if (fixture.IsTwoFrontsMarine()) {
            Require((fixture._pAblSpells & GetSpellBitmask(SpellID::Healing))==0,"Marine no innate heal");
            Require((fixture._pAblSpells & GetSpellBitmask(SpellID::TrapDisarm))==0,"Marine no innate disarm");
        }
        InitializeItem(fixture.SpdList[0], static_cast<_item_indexes>(item->second));
        fixture.executedSpell.spellType=SpellType::Skill;
        fixture.SetResourceValues({6400,6400,6400,6400,12800,12800,12800,12800});
        Require(CheckSpell(fixture,SpellID::UltimateSacrifice,SpellType::Skill,true)==SpellCheckResult::Success,"sacrifice cast permitted");
        CastSpell(fixture,SpellID::UltimateSacrifice,{},{},0);
        Require(fixture._pHitPoints==3200 && fixture._pMana==12800 && fixture.infiniteBottleEnergy==2880,"real sacrifice overflow limited by sacrificed HP");
        fixture.UseInfiniteBottle(DamageKind::Physical);
        Require(fixture._pHitPoints==6080 && fixture.infiniteBottleEnergy==0,"bottle loop has ten percent loss");
        fixture.SetResourceValues({3200,6400,3200,6400,0,12800,0,12800});
        CastSpell(fixture,SpellID::UltimateSacrifice,{},{},0);
        Require(fixture._pHitPoints==64 && fixture._pMana==12544,"low HP proportional recharge reserves one HP");
        Require(CheckSpell(fixture,SpellID::UltimateSacrifice,SpellType::Skill,true)!=SpellCheckResult::Success,"cannot sacrifice final HP");
        fixture.SetResourceValues({6400,6400,6400,6400,0,12800,0,12800});
        CastSpell(fixture,SpellID::UltimateSacrifice,{},{},0);
        Require(fixture._pHitPoints==3200 && fixture._pMana==12800 && fixture.infiniteBottleEnergy==0,"real direct mana recharge is uncapped");
        fixture._pIFlags |= ItemSpecialEffect::NoMana;
        Require(CheckSpell(fixture,SpellID::UltimateSacrifice,SpellType::Skill,true)!=SpellCheckResult::Success,"NoMana prevents sacrifice");
        fixture._pIFlags &= ~ItemSpecialEffect::NoMana;
        fixture.SetResourceValues({32000000,64000000,32000000,64000000,0,64000000,0,64000000});
        CastSpell(fixture,SpellID::UltimateSacrifice,{},{},0);
        Require(fixture._pHitPoints==64 && fixture._pMana==63999872,"million-HP cast retains exact fixed-point precision");
        Item repair; repair._iMaxDur=84; repair._iDurability=1;
        RepairItem(repair,1); Require(repair._iDurability==84 && repair._iMaxDur==84,"repair has no permanent drawback");
        Item recharge; recharge._itype=ItemType::Staff; recharge._iSpell=SpellID::Firebolt; recharge._iMaxCharges=40; recharge._iCharges=1;
        RechargeItem(recharge,fixture); Require(recharge._iCharges==40 && recharge._iMaxCharges==40,"recharge has no permanent drawback");
        std::cout << "[QA] class " << id << " PASS\n";
    }
    fixture=std::move(savedFixture);

    // Real quick-use handler works with the bottle in inventory, not only in the belt.
    Player &local = *MyPlayer;
    local._pClass = HeroClass::Warrior;
    local.SetResourceValues({3200,6400,3200,6400,640,1280,640,1280});
    Require(!local.TryDepositPotion(IMISC_FULLHEAL), "no Bottle: keep ordinary pickup");
    InitializeItem(local.InvList[0], static_cast<_item_indexes>(item->second));
    local._pNumInv = 1;
    Require(local.HasInfiniteBottle(), "inventory Bottle recognition");
    Require(local.TryDepositPotion(IMISC_FULLREJUV, false) && local.infiniteBottleEnergy == 0, "potion preview is non-mutating");
    Require(local.TryDepositPotion(IMISC_FULLREJUV) && local.infiniteBottleEnergy == 7680, "full rejuvenation deposits exact HP and mana once");
    Require(!local.TryDepositPotion(IMISC_ELIXSTR), "elixirs remain physical items");
    local.infiniteBottleEnergy = 640;
    UseBeltItem(BeltItemType::Mana);
    Require(local._pMana == 1280 && local._pHitPoints == 3200 && local.infiniteBottleEnergy == 0, "quick mana prioritizes mana from inventory Bottle");
    local.infiniteBottleEnergy = 640;
    UseBeltItem(BeltItemType::Healing);
    Require(local._pHitPoints == 3840 && local.infiniteBottleEnergy == 0 && local.HasInfiniteBottle(), "quick health uses reusable Bottle");
    local.infiniteBottleEnergy = MaxStat - 1;
    Require(!local.TryDepositPotion(IMISC_FULLHEAL) && local.infiniteBottleEnergy == MaxStat - 1, "overflow keeps physical potion");
    local = {};

    PlayerPack packed{};
    std::cout << "[QA] pack player\n";
    PackPlayer(packed,player);
    std::cout << "[QA] unpack player\n";
    UnPackPlayer(packed,player);
    Require(player._pExperience == 5000000000ULL,"wide XP native roundtrip");
    Require(player.infiniteBottleEnergy == 6000000000LL,"wide Bottle native roundtrip");
    Require(player.HasInfiniteBottle(),"Bottle item native roundtrip");
    Require(player.helysDefense.cooldownMs == 43210,"defense cooldown native roundtrip");
    Require(player.GetResourceValues() == ResourceValues{3200,6400,3200,6400,640,1280,640,1280},"base/current pool native roundtrip");
    std::cout << "[QA] use Infinite Bottle\n";
    player.UseInfiniteBottle();
    Require(player._pHitPoints==6400 && player._pMana==1280,"native Bottle fills both pools");
    Require(player.infiniteBottleEnergy==6000000000LL-3840,"native Bottle exact debit");
    PackPlayer(packed,player);
    packed.reserved3[3]=3; // Older wide hero has no defense record.
    UnPackPlayer(packed,player);
    Require(player.helysDefense.cooldownMs==0 && player.infiniteBottleEnergy==6000000000LL-3840,"v3 migration");
    std::cout << "HELYS RPG native packed hero + Bottle roundtrip PASS\n";

    // Use real archive APIs instead of testing only the in-memory envelope.
    std::cout << "[QA] prepare isolated save archive\n";
    paths::SetPrefPath(saveDir.string());
    gSaveNumber=0;
    const auto gunMapping=ItemMappingIdsToIndices.find(20003);
    Require(gunMapping!=ItemMappingIdsToIndices.end(),"native firearm mapping is loaded");
    Item &gun=player.InvList[0];
    InitializeItem(gun,static_cast<_item_indexes>(gunMapping->second));
    gun._iSeed=987654;
    gun._iMinDam=5000000000LL;
    gun._iMaxDam=6000000000LL;
    gun._iPLFR=-4000000000LL;
    gun._iPLMana=7000000000LL;
    gun.helysLifeSteal=8000000000LL;
    gun.helysArmorPenetration=9000000000LL;
    gun.helysElementPenetration=10000000000LL;
    player._pNumInv=1;
    player.InvGrid[0]=1;
    player.helysDefense.cooldownMs=32100;
    MyPlayer=&player;
    MyPlayerId=1;
    std::cout << "[QA] write hero archive\n";
    pfile_write_hero(false);
    MyPlayer=&Players[0];
    MyPlayerId=0;

    // A fresh object ensures none of the sentinel values survive from memory.
    player={};
    std::cout << "[QA] read hero archive / inventory\n";
    pfile_read_player_from_save(gSaveNumber,player);
    Require(player._pExperience==5000000000ULL,"actual hero archive wide XP");
    Require(player.infiniteBottleEnergy==6000000000LL-3840,"actual hero archive wide Bottle reserve");
    Require(player.HasInfiniteBottle(),"actual hero archive Bottle item");
    Require(player.helysDefense.cooldownMs==32100,"actual hero archive defense cooldown");
    Require(player._pNumInv==1 && !player.InvList[0].isEmpty(),"actual hero archive inventory");
    const auto requireWideItem=[&] {
    const Item &restored=player.InvList[0];
    Require(restored.IDidx==static_cast<_item_indexes>(gunMapping->second) && restored._iSeed==987654,"actual item mapping and seed");
    Require(restored._iMinDam==5000000000LL && restored._iMaxDam==6000000000LL,"actual item wide damage");
    Require(restored._iPLFR==-4000000000LL && restored._iPLMana==7000000000LL,"actual item signed wide resource affixes");
    Require(restored.helysLifeSteal==8000000000LL && restored.helysArmorPenetration==9000000000LL && restored.helysElementPenetration==10000000000LL,"actual item wide special affixes");
    };
    requireWideItem();
    std::cout << "HELYS RPG actual hero/item archive roundtrip PASS\n";

    // Also cover the game archive's separate SavePlayer/LoadPlayer path.
    // The test record has a trailing sentinel to catch layout drift.
    giNumberOfLevels=17;
    player._pmode=PM_STAND;
    player.walkpath[0]=WALK_NONE;
    player.setLevel(1);
    player.helysDefense.cooldownMs=23456;
    player.SetResourceValues({3200,6400,3200,6400,640,1280,640,1280});
    {
#ifdef UNPACKED_SAVES
        const auto recordDir=saveDir/"single_1_sv";
        std::filesystem::create_directory(recordDir);
        SaveWriter recordWriter(recordDir.string()+"/");
#else
        SaveWriter recordWriter((saveDir/"single_1.sv").string(),false);
#endif
        std::cout << "[QA] write full player record\n";
        SaveHelysQaPlayerRecord(recordWriter,player);
        std::cout << "[QA] write missile record\n";
        SaveHelysQaMissileRecord(recordWriter);
    }
    player={};
    std::cout << "[QA] read full player record\n";
    Require(LoadHelysQaPlayerRecord(1,player),"full player record exact byte consumption");
    Require(player._pExperience==5000000000ULL && player.infiniteBottleEnergy==6000000000LL-3840,"full player record wide XP and reserve");
    Require(player.helysDefense.cooldownMs==23456 && player.HasInfiniteBottle(),"full player record defense and Bottle");
    Require(player.GetResourceValues()==ResourceValues{3200,6400,3200,6400,640,1280,640,1280},"full player record resource pools");
    requireWideItem();
    std::cout << "HELYS RPG full game-player record roundtrip PASS\n";
    std::cout << "[QA] read missile record\n";
    Require(LoadHelysQaMissileRecord(1),"missile record wide damage and paid overcharge snapshot");
    MyPlayer = &player;
    std::cout << "[QA] test native Overcharge prices and debit\n";
    GetOptions().Gameplay.helysOvercharge.SetValue(50);
    Require(player.GetOverchargeStep()==50,"native stored slider");
    Require(Players[0].GetOverchargeStep()==10,"nonlocal slider isolation");
    const auto baseCost=GetSpellActionMana(player,SpellID::Firebolt,SpellType::Spell,10);
    Require(baseCost>0 && GetSpellActionMana(player,SpellID::Firebolt,SpellType::Spell,50)==10*baseCost,"native learned spell cost");
    Require(GetSpellActionMana(player,SpellID::Firebolt,SpellType::Scroll,50)==10*baseCost,"native paid scroll cost");
    Require(GetSpellActionMana(player,SpellID::TownPortal,SpellType::Spell,50)==GetSpellActionMana(player,SpellID::TownPortal,SpellType::Spell,10),"utility price unchanged");
    player._pMana=641; player._pManaBase=641;
    Require(player.PayOvercharge(640) && player._pMana==1 && player._pManaBase==1,"native exact mana debit");
    Require(!player.PayOvercharge(2) && player._pMana==1,"native insufficient mana guard");
    GetOptions().Gameplay.helysOvercharge.SetValue(10);
    MyPlayer = &Players[0];
    std::cout << "HELYS Overcharge native prices, debit and missile record PASS\n";
}
