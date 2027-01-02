/**
 * @file fp/fp_autotest.cpp
 *
 * Debug-only scripted run of the first-person view for visual checks that need no window focus or input.
 *
 * Set FP_TEST_STEPS to a ';'-separated list and start the game (SDL_VIDEODRIVER=offscreen works). The menu is
 * clicked through by a helper thread (FP_TEST_MENU_KEYS = number of Return presses). One step runs per frame, after
 * the game has been running for a moment:
 *   wait:N            do nothing for N frames
 *   key:NAME          queue real SDL keyboard input after entering the game
 *   state             log the current menu-active and Overcharge state
 *   sacrificebook     open and highlight Ultimate Sacrifice in the real speedbook
 *   sacrificeselect   select highlighted skill using native UI selection
 *   sacrificecast     cast via the native player spell action
 *   sacrificeexact:H:M:PATH   set live current HP/mana %, invoke native selected skill, capture before/after viewport before regeneration
 *   resources         log live HP, mana and Bottle resource state
 *   raycapture:N:PATH capture N distinct paid rendered rays with full HUD; bounded wait
 *   lua:CODE          run a Lua console line (CODE may contain ':' but not ';')
 *   shot:PATH         render the first-person view into a PPM file
 *   iso:PATH          rejected: FPS-only gameplay
 *   frame:PATH        save the full previous framebuffer, including the HUD
 *   horizonface:N    face one of 8 native directions using the real standing animation (any equipment)
 *   blockframe:PATH   initiate native block animation and capture that exact completed frame (visual QA)
 * FP_TEST_MENU_SCRIPT optionally overrides Return presses with comma-separated enter, esc, up,
 * down, left, right, text:NAME and wait:MS commands (for isolated new heroes).
 *   bench:N           log the average frame time over the next N frames
 *   quit              leave the game
 */
#ifdef _DEBUG
#include "fp/fp_autotest.hpp"

#include <chrono>
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <thread>
#include <vector>

#include <SDL.h>

#include "diablo.h"
#include "automap.h"
#include "engine/sound.h"
#include "cursor.h"
#ifndef USE_SDL1
#include "controls/control_mode.hpp"
#include "controls/game_controls.h"
#include "controls/touch/gamepad.h"
#include "controls/touch/event_handlers.h"
#endif
#include "panels/spell_list.hpp"
#include "spells.h"
#include "engine/dx.h"
#include "engine/palette.h"
#include "engine/surface.hpp"
#include "fp/fp_view.hpp"
#include "fp/fp_teleport_vision.hpp"
#include "fp/fp_raycast.hpp"
#include "fp/fp_controls.hpp"
#include <cmath>
#include "lua/repl.hpp"
#include "levels/gendung.h"
#include "game_mode.hpp"
#include "gmenu.h"
#include "options.h"
#include "player.h"
#include "inv.h"
#include "items.h"
#include "tables/itemdat.h"
#include "two_fronts/helys_hud.hpp"
#include "two_fronts/native_gear.hpp"
#include "utils/log.hpp"
#include "utils/ui_fwd.h"

namespace devilution::fp {

namespace {

const int WarmupFrames = [] { const char *value=std::getenv("FP_TEST_WARMUP"); return value?std::clamp(std::atoi(value),1,45):45; }();

std::vector<std::string> Steps;
size_t NextStep = 0;
int Frame = 0;
int WaitFrames = 0;
int BenchFrames = 0;
int BenchTotal = 0;
std::string PendingBlockCapture;
std::string RayPrefix;
unsigned RayRemaining=0, RayFrames=0, RayCaptured=0;
std::array<uint64_t,2> RayLastSerial{};
bool RayReady=false;

Uint32 BenchStart = 0;

void PushMenuKey(SDL_Keycode key)
{
	for (const SDL_EventType type : { SDL_KEYDOWN, SDL_KEYUP }) {
		SDL_Event event {};
		event.type = type;
		event.key.keysym.sym = key;
		event.key.keysym.scancode = SDL_GetScancodeFromKey(key);
		event.key.state = type == SDL_KEYDOWN ? SDL_PRESSED : SDL_RELEASED;
		SDL_PushEvent(&event);
		std::this_thread::sleep_for(std::chrono::milliseconds(60));
	}
}

void MenuKeyThread(int presses)
{
	std::this_thread::sleep_for(std::chrono::seconds(4));
	for (int i = 0; i < presses; i++) {
		PushMenuKey(SDLK_RETURN);
		std::this_thread::sleep_for(std::chrono::milliseconds(2500));
	}
}

// Optional, explicit input sequence for a new scratch player. Default menu automation is unchanged.
void MenuScriptThread(std::string script)
{
    std::this_thread::sleep_for(std::chrono::seconds(4));
    size_t pos = 0;
    while (pos < script.size()) {
        const size_t end = script.find(',', pos);
        const auto token = script.substr(pos, end == std::string::npos ? std::string::npos : end - pos);
        if (token.rfind("wait:", 0) == 0) {
            const int ms = std::atoi(token.c_str() + 5);
            if (ms > 0 && ms <= 60000) std::this_thread::sleep_for(std::chrono::milliseconds(ms));
        } else if (token.rfind("text:", 0) == 0) {
            SDL_Event event {};
            event.type = SDL_TEXTINPUT;
            const auto value = token.substr(5);
            if (value.size() < sizeof(event.text.text)) {
                std::memcpy(event.text.text, value.c_str(), value.size() + 1);
                SDL_PushEvent(&event);
            }
        } else {
            const auto key = token == "enter" ? SDLK_RETURN : token == "esc" ? SDLK_ESCAPE :
                token == "up" ? SDLK_UP : token == "down" ? SDLK_DOWN :
                token == "left" ? SDLK_LEFT : token == "right" ? SDLK_RIGHT :
            token == "i" ? SDLK_i : token == "q" ? SDLK_q : token == "f2" ? SDLK_F2 : SDLK_UNKNOWN;
            if (key != SDLK_UNKNOWN) PushMenuKey(key);
            else LogInfo("autotest unknown menu command: {}", token);
        }
        if (end == std::string::npos) break;
        pos = end + 1;
    }
}

void WriteShot(const std::string &path)
{
	OwnedSurface surface(gnScreenWidth, gnViewportHeight);
	DrawFirstPersonView(surface);
	if (FILE *f = std::fopen(path.c_str(), "wb")) {
		std::fprintf(f, "P6\n%d %d\n255\n", surface.w(), surface.h());
		for (int y = 0; y < surface.h(); y++) {
			for (int x = 0; x < surface.w(); x++) {
				const SDL_Color c = logical_palette[*surface.at(x, y)];
				const uint8_t rgb[3] = { c.r, c.g, c.b };
				std::fwrite(rgb, 1, 3, f);
			}
		}
		std::fclose(f);
	}
}

/** @brief Writes the screen buffer of the previous frame (the original view when first person is off), without the panel. */
void WriteIsoShot(const std::string &path, bool full = false)
{
	const Surface screen = GlobalBackBuffer();
	const int height = full ? screen.h() : gnViewportHeight;
	if (FILE *f = std::fopen(path.c_str(), "wb")) {
		std::fprintf(f, "P6\n%d %d\n255\n", screen.w(), height);
		for (int y = 0; y < height; y++) {
			for (int x = 0; x < screen.w(); x++) {
				const SDL_Color c = system_palette[*screen.at(x, y)];
				const uint8_t rgb[3] = { c.r, c.g, c.b };
				std::fwrite(rgb, 1, 3, f);
			}
		}
		std::fclose(f);
	}
}

struct Starter {
	Starter()
	{
		const char *steps = std::getenv("FP_TEST_STEPS");
		if (steps == nullptr)
			return;
		std::string rest = steps;
		size_t pos = 0;
		while (pos <= rest.size()) {
			const size_t end = rest.find(';', pos);
			Steps.push_back(rest.substr(pos, end == std::string::npos ? std::string::npos : end - pos));
			if (end == std::string::npos)
				break;
			pos = end + 1;
		}
		const char *keys = std::getenv("FP_TEST_MENU_KEYS");
		const char *menuScript = std::getenv("FP_TEST_MENU_SCRIPT");
		if (menuScript != nullptr && *menuScript != '\0')
			std::thread(MenuScriptThread, std::string(menuScript)).detach();
		else
			std::thread(MenuKeyThread, keys != nullptr ? std::atoi(keys) : 3).detach();
	}
};
const Starter StarterInstance;

} // namespace

void AutotestTick()
{
	if (NextStep < Steps.size() || BenchFrames > 0)
		PauseMode = 0; // the offscreen window never has focus, which would pause the game (once the steps are done, a
		               // player at a window may pause again)
	if (BenchFrames > 0) {
		if (--BenchFrames == 0)
			LogInfo("autotest bench: {:.1f} ms per frame over {} frames", static_cast<double>(SDL_GetTicks() - BenchStart) / BenchTotal, BenchTotal);
		return;
	}
	if (NextStep >= Steps.size())
		return;
	if (++Frame < WarmupFrames)
		return;
	if (RayRemaining>0) {
        if(++RayFrames<=180) return;
        LogInfo("autotest raycapture timeout: {} remaining={}",RayPrefix,RayRemaining);
        RayRemaining=0;RayReady=false;
    }
    if (WaitFrames > 0) {
		WaitFrames--;
		return;
	}
	const std::string step = Steps[NextStep++];
	if (step.rfind("wait:", 0) == 0) {
		WaitFrames = std::atoi(step.c_str() + 5);
	} else if (step.rfind("lua:", 0) == 0) {
		const auto result = RunLuaReplLine(step.substr(4));
		LogInfo("autotest lua: {}", result.has_value() ? *result : "error: " + result.error());
	} else if (step.rfind("key:", 0) == 0) {
        const auto token = step.substr(4);
        const auto key = token == "enter" ? SDLK_RETURN : token == "esc" ? SDLK_ESCAPE :
            token == "up" ? SDLK_UP : token == "down" ? SDLK_DOWN :
            token == "left" ? SDLK_LEFT : token == "right" ? SDLK_RIGHT :
            token == "i" ? SDLK_i : token == "q" ? SDLK_q : token == "f2" ? SDLK_F2 :
            token == "[" ? SDLK_LEFTBRACKET : token == "]" ? SDLK_RIGHTBRACKET : SDLK_UNKNOWN;
        if (key != SDLK_UNKNOWN) {
            PushMenuKey(key);
            LogInfo("autotest key: {}", token);
        } else {
            LogInfo("autotest unknown game key: {}", token);
        }
    } else if (step == "sacrificebook") {
        DoSpeedBook();
        for (const auto &item : GetSpellListItems()) {
            if (item.id != SpellID::UltimateSacrifice || item.type != SpellType::Skill) continue;
            MousePosition = { item.location.x + 10, item.location.y - 10 };
            SetCursorPos(MousePosition);
            LogInfo("autotest sacrificebook: skill present, x={} y={}", MousePosition.x, MousePosition.y);
            break;
        }
    } else if (step == "sacrificeselect") {
        for (const auto &item : GetSpellListItems()) {
            if (item.id == SpellID::UltimateSacrifice && item.type == SpellType::Skill) {
                MousePosition = { item.location.x + 10, item.location.y - 10 };
                SetCursorPos(MousePosition);
                break;
            }
        }
        SetSpell();
        LogInfo("autotest selected spell={} type={}", static_cast<int>(MyPlayer->_pRSpell), static_cast<int>(MyPlayer->_pRSplType));
    } else if (step == "sacrificecast") {
        MousePosition = { 200, 150 };
        cursPosition = MyPlayer->position.tile;
        CheckPlrSpell(true);
    } else if (step.rfind("sacrificeexact:",0)==0 && !gbIsMultiplayer && MyPlayer!=nullptr) {
        auto &p=*MyPlayer;
        const auto first=step.find(':',15),second=first==std::string::npos?first:step.find(':',first+1);
        if(first!=std::string::npos && second!=std::string::npos && p._pRSpell==SpellID::UltimateSacrifice && p._pRSplType==SpellType::Skill){
            using namespace two_fronts::rpg;
            const int hp=std::clamp(std::atoi(step.c_str()+15),1,100),mana=std::clamp(std::atoi(step.c_str()+first+1),0,100);
            const auto path=step.substr(second+1);
            SetPlayerHitPoints(p,Scale(p._pMaxHP,hp,100).value);
            p._pMana=Scale(p._pMaxMana,mana,100).value;
            p._pManaBase=SignedSub(p._pMana,SignedSub(p._pMaxMana,p._pMaxManaBase));
            const auto beforeHp=p._pHitPoints,beforeMana=p._pMana,beforeBottle=p.infiniteBottleEnergy;
            const auto expected=UltimateSacrifice(beforeHp,p._pMaxHP,beforeMana,p._pMaxMana,p.HasInfiniteBottle()?MaxStat-Positive(beforeBottle):0);
            // Only debug fixtures may establish resource ratios. The actual
            // selected native skill performs the trade, never this harness.
            SDL_Delay(350);WriteShot(path+"-before.ppm");
            const auto oldExecuted=p.executedSpell;
            p.executedSpell.spellType=p._pRSplType;
            const bool allowed=CheckSpell(p,p._pRSpell,p._pRSplType,true)==SpellCheckResult::Success;
            if(allowed)CastSpell(p,p._pRSpell,{},{},0);
            p.executedSpell=oldExecuted;
            const bool match=allowed==(expected.hpCost!=0) && beforeHp-p._pHitPoints==expected.hpCost
                && p._pMana-beforeMana==expected.manaGain && p.infiniteBottleEnergy-beforeBottle==expected.bottleGain;
            LogInfo("autotest sacrificeexact hp={}/{} -> {} mana={}/{} -> {} bottle={} -> {} allowed={} expected={} recharge_bp={}",beforeHp,p._pMaxHP,p._pHitPoints,beforeMana,p._pMaxMana,p._pMana,beforeBottle,p.infiniteBottleEnergy,allowed,match,expected.rechargeBasisPoints);
            SDL_Delay(350);WriteShot(path+"-after.ppm");
        } else LogInfo("autotest sacrificeexact: rejected, select Ultimate Sacrifice first");
    } else if (step == "audiocheck") {
#ifndef NOSOUND
        LogInfo("autotest audiocheck passed={}", HelysCheckAudioMix());
#else
        LogInfo("autotest audiocheck unavailable (NOSOUND)");
#endif
    } else if (step == "handswap" && !gbIsMultiplayer && MyPlayer != nullptr) {
        auto &p = *MyPlayer;
        std::swap(p.InvBody[INVLOC_HAND_LEFT],p.InvBody[INVLOC_HAND_RIGHT]);
        CalcPlrInv(p,true);
        SyncHelysFirearmEquipment(p);
        LogInfo("autotest handswap left={} right={}",p.InvBody[INVLOC_HAND_LEFT].isEmpty() ? "empty" : p.InvBody[INVLOC_HAND_LEFT]._iIName,p.InvBody[INVLOC_HAND_RIGHT].isEmpty() ? "empty" : p.InvBody[INVLOC_HAND_RIGHT]._iIName);
    } else if (step.rfind("horizonfixture:",0)==0 && !gbIsMultiplayer && MyPlayer!=nullptr) {
        // Exact tier fixture for disposable local heroes. Event versions go
        // through the real seeded Godlike picker and native equipment checks.
        const int mapping=std::atoi(step.c_str()+15);
        auto &p=*MyPlayer;
        bool equipped=false;
        if (mapping>=20015 && mapping<20018) {
            const auto it=ItemMappingIdsToIndices.find(mapping);
            if(it!=ItemMappingIdsToIndices.end()){
                Item shield{};
                InitializeItem(shield,static_cast<_item_indexes>(it->second));
                GenerateNewSeed(shield);
                shield.updateRequiredStatsCacheForPlayer(p);
                equipped=AutoEquip(p,shield);
            }
        } else if (mapping>=21030 && mapping<21033) {
            const int count=p._pNumInv;
            if(SpawnHelysGodlikeItem(mapping) && p._pNumInv==count+1) {
                Item shield=p.InvList[count];
                equipped=AutoEquip(p,shield);
                if(equipped)p.RemoveInvItem(count);
            }
        }
        int tint=-1,baseMapping=-1;
        for(const auto hand:{INVLOC_HAND_LEFT,INVLOC_HAND_RIGHT}){
            const auto &shield=p.InvBody[hand];
            if(p.HelysEquipItem(shield).kind==two_fronts::EquipKind::Horizon) {
                tint=static_cast<int>(two_fronts::EquippedHorizonTint(shield));
                baseMapping=AllItemsList[shield.IDidx].iMappingId;
            }
        }
        LogInfo("autotest horizonfixture mapping={} base={} tint={} equipped={}",mapping,baseMapping,tint,equipped);
    } else if (step == "energyclear" && !gbIsMultiplayer && MyPlayer!=nullptr) {
        // Only scripted disposable QA heroes; avoid filling their backpacks
        // while walking all twelve native unique equipment fixtures.
        for(auto hand:{INVLOC_HAND_LEFT,INVLOC_HAND_RIGHT})
            if(!MyPlayer->InvBody[hand].isEmpty())RemoveEquipment(*MyPlayer,hand,false);
        CalcPlrInv(*MyPlayer,true);
        LogInfo("autotest energyclear: hands cleared");
    } else if (step.rfind("energymana:",0)==0 && !gbIsMultiplayer && MyPlayer!=nullptr) {
        auto &p=*MyPlayer;
        const int percent=std::clamp(std::atoi(step.c_str()+11),0,100);
        p._pMana=two_fronts::rpg::Scale(p._pMaxMana,percent,100).value;
        p._pManaBase=two_fronts::rpg::SignedSub(p._pMana,two_fronts::rpg::SignedSub(p._pMaxMana,p._pMaxManaBase));
        LogInfo("autotest mana fixture {}: {}/{}",percent,p._pMana,p._pMaxMana);
        const size_t path=step.find(':',11);
        if(path!=std::string::npos){ SDL_Delay(350); WriteShot(step.substr(path+1)); }
    } else if (step.rfind("energyfire:",0)==0 && !gbIsMultiplayer && MyPlayer!=nullptr) {
        const auto token=step.substr(11);
        MousePosition={gnScreenWidth/2,gnViewportHeight/2};
        const bool owned=SetHelysFirearmButton(token=="right"||token=="rightup",token=="left"||token=="right");
        LogInfo("autotest energyfire {} owned={}",token,owned);
    } else if ((step=="energyzoom:down" || step=="energyzoom:up") && !gbIsMultiplayer && MyPlayer!=nullptr) {
        const bool owned=SetHelysZoom(step=="energyzoom:down");
        LogInfo("autotest {} owned={} active={}",step,owned,HelysSniperZoomActive());
    } else if (step.rfind("energymotor:",0)==0 && !gbIsMultiplayer && MyPlayer!=nullptr) {
        const unsigned hand=unsigned(std::atoi(step.c_str()+12));
        LogInfo("autotest energymotor {} result={}",hand,hand<2 && ToggleHelysMotor(hand));
    } else if(step=="energytrace" && MyPlayer!=nullptr) {
        const auto &p=*MyPlayer;
        for(unsigned i=0;i<2;++i){
            const auto &t=p.firearmTraces[i];
            const auto id=p.EquippedFirearm(i?INVLOC_HAND_RIGHT:INVLOC_HAND_LEFT);
            LogInfo("autotest energytrace hand={} id={} serial={} rotor={} spin={} age={} mana={}",i,static_cast<int>(id),t.serial,p.firearmClocks[i].RotorMilliradians(id),p.firearmClocks[i].SpinFor(id),p.firearmClocks[i].ShotAgeMs(id),p._pMana);
        }
    } else if(step.rfind("raycapture:",0)==0 && !gbIsMultiplayer && MyPlayer!=nullptr) {
        const auto sep=step.find(':',11);
        if(sep!=std::string::npos){
            RayRemaining=unsigned(std::clamp(std::atoi(step.c_str()+11),1,24));
            RayPrefix=step.substr(sep+1);RayFrames=RayCaptured=0;RayLastSerial={};RayReady=false;
        }
    } else if (step == "godlikecheck" && !gbIsMultiplayer && MyPlayer != nullptr) {
        // Disposable single-player QA fixture only. Use the actual picker action
        // and inventory insertion, then remove only the newly added item.
        auto &p = *MyPlayer;
        unsigned passed = 0;
        for (const int mapping : two_fronts::hud::GodlikeMappings) {
            const int count = p._pNumInv;
            const int floor = ActiveItemCount;
            const auto target = UniqueItemMappingIdsToIndices.find(mapping);
            const bool spawned = SpawnHelysGodlikeItem(mapping);
            const bool ok = spawned && p._pNumInv == count + 1 && ActiveItemCount == floor
                && target != UniqueItemMappingIdsToIndices.end()
                && p.InvList[count]._iUid == target->second
                && p.InvList[count]._iMagical == ITEM_QUALITY_UNIQUE
                && p.InvList[count]._iIdentified;
            LogInfo("autotest godlikecheck mapping={} success={} count={} -> {} floor={} -> {}",
                mapping, ok, count, p._pNumInv, floor, ActiveItemCount);
            if (p._pNumInv == count + 1)
                p.RemoveInvItem(count);
            passed += ok;
        }
        // Real insertion must fail harmlessly if no inventory slot is free.
        auto grid = std::to_array(p.InvGrid);
        std::fill(std::begin(p.InvGrid), std::end(p.InvGrid), int8_t{1});
        const int before = p._pNumInv;
        const int floor = ActiveItemCount;
        const bool rejected = !SpawnHelysGodlikeItem(two_fronts::hud::GodlikeMappings.front());
        std::copy(grid.begin(), grid.end(), std::begin(p.InvGrid));
        const bool fullOk = rejected && p._pNumInv == before && ActiveItemCount == floor;
        const bool tamedRejected = !SpawnHelysGodlikeItem(21015);
        LogInfo("autotest godlikecheck summary={}/{} full_inventory={} tamed_rejected={}",
            passed, two_fronts::hud::GodlikeMappings.size(), fullOk, tamedRejected);
    } else if (step.rfind("teleportfixture:", 0) == 0) {
        const int wanted = std::atoi(step.c_str() + 16);
        CancelTeleportVision();
        MyPlayer->_pRSpell = SpellID::Teleport;
        MyPlayer->_pRSplType = SpellType::Skill;
        bool found = false;
        constexpr std::array<Displacement,4> dirs{{{1,0},{0,1},{-1,0},{0,-1}}};
        for (int y=1; y<MAXDUNY-1 && !found; ++y) for(int x=1; x<MAXDUNX-1 && !found; ++x) {
            const Point start{x,y};
            if (!PosOkPlayer(*MyPlayer,start) || IsOpaque(start) || dMonster[x][y] != 0) continue;
            for (int dir=0; dir<4 && !found; ++dir) {
                int walls=0; bool wasWall=false;
                for(int d=1; d<=20; ++d) {
                    const Point dest=start+dirs[dir]*d;
                    if(!InDungeonBounds(dest)) break;
                    const bool wall=IsOpaque(dest);
                    if(wall && !wasWall) ++walls;
                    wasWall=wall;
                    if(walls!=wanted || wall || !PosOkPlayer(*MyPlayer,dest) || dMonster[dest.x][dest.y]!=0 || d<3) continue;
                    if(!TeleportPlayer(start)) break;
                    SetViewAngles(dir*1.57079632679F, -EyeHeight/static_cast<float>(d));
                    LogInfo("autotest teleportfixture walls={} start={},{} expected={},{} distance={}",walls,x,y,dest.x,dest.y,d);
                    found=true; break;
                }
            }
        }
        if(!found) LogInfo("autotest teleportfixture unavailable walls={}",wanted);
    } else if (step == "teleportstate") {
        const auto t = GetTeleportAimTarget();
        LogInfo("autotest teleport vision={} requested={},{} destination={},{} exact={} mana={} player={},{}", TeleportVisionActive(),
            t.requested ? t.requested->x : -1, t.requested ? t.requested->y : -1,
            t.destination ? t.destination->x : -1, t.destination ? t.destination->y : -1, t.exact, MyPlayer->_pMana, MyPlayer->position.tile.x, MyPlayer->position.tile.y);
    } else if (step == "teleportcast") {
        CheckPlrSpell(true, SpellID::Teleport, SpellType::Skill);
    } else if (step == "teleportcancel") {
        PressEscKey();
    } else if (step.rfind("cameraheading:",0)==0) {
        SetViewAngles(float(std::atof(step.c_str()+14))*3.14159265358979323846F/180.F,GetViewState().pitch);
    } else if (step == "headingstate") {
        const auto v=GetViewState();
        LogInfo("autotest heading yaw={} camera={} actor={} map={} mode={} pos={},{}",
            v.yaw,static_cast<int>(GetCameraFacingDirection()),static_cast<int>(MyPlayer->_pdir),
            static_cast<int>(GetAutomapPlayerFacing(*MyPlayer)),static_cast<int>(MyPlayer->_pmode),v.x,v.y);
    } else if (step.rfind("mapmode:",0)==0) {
        const auto type=step.substr(8);
        if (type=="off") AutomapActive=false;
        else {
            SetAutomapType(type=="mini"?AutomapType::Minimap:type=="transparent"?AutomapType::Transparent:AutomapType::Opaque);
            StartAutomap();
        }
#ifndef USE_SDL1
    } else if (step=="touchlook45") {
        ControlMode=ControlDevice=ControlTypes::VirtualGamepad;
        ActivateVirtualGamepad();
        SDL_Event finger {};
#ifdef USE_SDL3
        finger.tfinger.fingerID=128;
        finger.type=SDL_EVENT_FINGER_DOWN;
#else
        finger.tfinger.fingerId=128;
        finger.type=SDL_FINGERDOWN;
#endif
        finger.tfinger.x=.40F;
        finger.tfinger.y=.28F;
        const bool down=HandleTouchEvent(finger);
#ifdef USE_SDL3
        finger.type=SDL_EVENT_FINGER_MOTION;
#else
        finger.type=SDL_FINGERMOTION;
#endif
        finger.tfinger.x+=.125F;
        const bool motion=HandleTouchEvent(finger);
#ifdef USE_SDL3
        finger.type=SDL_EVENT_FINGER_UP;
#else
        finger.type=SDL_FINGERUP;
#endif
        HandleTouchEvent(finger);
        LogInfo("autotest touchlook45 down={} motion={} mapAllows={}",down,motion,AutomapAllowsTouchLook());
    } else if (step.rfind("touchpad:",0)==0) {
        // Drive the real virtual-pad state in an isolated offscreen debug run.
        const auto sep=step.find(':',9);
        if (sep!=std::string::npos) {
            ControlMode=ControlDevice=ControlTypes::VirtualGamepad;
            ActivateVirtualGamepad();
            auto &pad=VirtualGamepadState.directionPad;
            const float dx=std::atof(step.substr(9,sep-9).c_str());
            const float dy=std::atof(step.c_str()+sep+1);
            pad.UpdatePosition({pad.area.position.x+int(std::lround(dx*pad.area.radius)),
                pad.area.position.y-int(std::lround(dy*pad.area.radius))});
        }
    } else if (step=="touchcontexts") {
        LogInfo("autotest touchcontexts firearms={} slots={},{} leftAttack={} rightAttack={} inventory={} floor={}",
            HelysFirearmControlsActive(), static_cast<int>(HelysTouchSlot(0)), static_cast<int>(HelysTouchSlot(1)),
            HelysTouchAttackAvailable(0), HelysTouchAttackAvailable(1), MyPlayer->_pNumInv, ActiveItemCount);
    } else if (step=="touchattackpair") {
        ControlMode=ControlDevice=ControlTypes::VirtualGamepad;
        ActivateVirtualGamepad();
        const auto send = [&](unsigned hand, bool down) {
            SDL_Event finger {};
#ifdef USE_SDL3
            finger.type=down ? SDL_EVENT_FINGER_DOWN : SDL_EVENT_FINGER_UP;
            finger.tfinger.fingerID=127+hand;
#else
            finger.type=down ? SDL_FINGERDOWN : SDL_FINGERUP;
            finger.tfinger.fingerId=127+hand;
#endif
            const auto &area=VirtualGamepadState.helysAttackButtons[hand].area;
            finger.tfinger.x=float(area.position.x)/gnScreenWidth;
            finger.tfinger.y=float(area.position.y)/gnScreenHeight;
            GameAction action;
            HandleTouchEvent(finger);
            HandleControllerButtonEvent(finger,{ControllerButton_NONE,!down},action);
            LogInfo("autotest touchattackpair hand={} down={} left={} right={} action={} nativeHand={} nativeHeld={}",
                hand,down,MyPlayer->firearmInput.held[0],MyPlayer->firearmInput.held[1],static_cast<int>(action.type),
                VirtualGamepadState.nativeAttackHand,HelysTouchNativeAttackHeld());
        };
        send(0,true);
        send(1,true);
        send(0,false);
        send(1,false);
    } else if (step=="touchconfirm" || step=="touchcancel" || step=="touchpickup" || step=="touchsecondary" || step=="touchattackleft" || step=="touchattackright" || step=="touchprimary") {
        ControlMode=ControlDevice=ControlTypes::VirtualGamepad;
        ActivateVirtualGamepad();
        const auto *button = step=="touchconfirm" ? &VirtualGamepadState.spellActionButton
            : step=="touchcancel" ? &VirtualGamepadState.cancelButton
            : step=="touchattackleft" ? &VirtualGamepadState.helysAttackButtons[0]
            : step=="touchattackright" ? &VirtualGamepadState.helysAttackButtons[1]
            : step=="touchprimary" ? &VirtualGamepadState.primaryActionButton : &VirtualGamepadState.secondaryActionButton;
        if (step=="touchpickup") {
            const unsigned count=ActiveItemCount;
            CreateRndUseful(MyPlayer->position.tile,false);
            if (ActiveItemCount!=count+1) { LogInfo("autotest touchpickup fixture failed"); return; }
            pcursitem=ActiveItems[count];
            cursPosition=Items[pcursitem].position;
            LogInfo("autotest touchpickup fixture item={} tile={},{} inventory={} floor={}",
                pcursitem,cursPosition.x,cursPosition.y,MyPlayer->_pNumInv,ActiveItemCount);
        }
        const auto &area=button->area;
        SDL_Event finger {};
#ifdef USE_SDL3
        finger.type=SDL_EVENT_FINGER_DOWN;
#else
        finger.type=SDL_FINGERDOWN;
#endif
        finger.tfinger.x=float(area.position.x)/gnScreenWidth;
        finger.tfinger.y=float(area.position.y)/gnScreenHeight;
#ifdef USE_SDL3
        finger.tfinger.fingerID=127;
#else
        finger.tfinger.fingerId=127;
#endif
        GameAction action;
        HandleTouchEvent(finger);
        HandleControllerButtonEvent(finger,{ControllerButton_NONE,false},action);
        LogInfo("autotest {} left={} right={} destAction={}",step,MyPlayer->firearmInput.held[0],MyPlayer->firearmInput.held[1],static_cast<int>(MyPlayer->destAction));
#ifdef USE_SDL3
        finger.type=SDL_EVENT_FINGER_UP;
#else
        finger.type=SDL_FINGERUP;
#endif
        HandleTouchEvent(finger);
        HandleControllerButtonEvent(finger,{ControllerButton_NONE,true},action);
#endif
    } else if (step == "freepos") {
        const auto &v=GetViewState();
        LogInfo("autotest freepos x={} y={} tile={},{}",v.x,v.y,MyPlayer->position.tile.x,MyPlayer->position.tile.y);
    } else if (step == "viewstate") {
        LogInfo("autotest viewstate fps={}", IsFirstPersonActive());
    } else if (step == "levelstate") {
        LogInfo("autotest levelstate hf={} level={} setlevel={} setlvlnum={} type={}",
            gbIsHellfire, currlevel, setlevel, static_cast<int>(setlvlnum), static_cast<int>(leveltype));
    } else if (step == "inventory") {
        LogInfo("autotest inventory count={} floor={}", MyPlayer->_pNumInv, ActiveItemCount);
        for (int i = 0; i < MyPlayer->_pNumInv; ++i) {
            const auto &item = MyPlayer->InvList[i];
            LogInfo("autotest inventory item={} uid={} identified={}", item._iIName, static_cast<int>(item._iUid), item._iIdentified);
        }
    } else if (step == "starterstate") {
        const auto &p = *MyPlayer;
        unsigned bottles = 0;
        const auto countBottle = [&](const Item &item) {
            if (!item.isEmpty() && item._iMiscId == IMISC_INFINITE_BOTTLE) ++bottles;
        };
        for (const auto &item : p.InvBody) countBottle(item);
        for (const auto &item : p.InvList) countBottle(item);
        for (const auto &item : p.SpdList) countBottle(item);
        LogInfo("autotest starterstate class={} gold={} actualGold={} bottles={}",
            static_cast<int>(p._pClass), p._pGold, CalculateGold(p), bottles);
    } else if (step == "resources") {
        const auto &p = *MyPlayer;
        LogInfo("autotest resources: class={} hp={}/{} mana={}/{} bottle={} mode={} spell={}",
            static_cast<int>(p._pClass), p._pHitPoints, p._pMaxHP, p._pMana, p._pMaxMana,
            p.infiniteBottleEnergy, static_cast<int>(p._pmode), static_cast<int>(p.executedSpell.spellId));
    } else if (step == "state") {
        LogInfo("autotest state: menu={} overcharge={}", gmenu_is_active(), *GetOptions().Gameplay.helysOvercharge);
	} else if (step.rfind("bench:", 0) == 0) {
		BenchTotal = BenchFrames = std::atoi(step.c_str() + 6);
		BenchStart = SDL_GetTicks();
	} else if (step.rfind("iso:", 0) == 0) {
		LogInfo("autotest iso rejected: FPS-only gameplay");
	} else if (step.rfind("frame:", 0) == 0) {
		WriteIsoShot(step.substr(6), true);
	} else if (step.rfind("horizonface:", 0) == 0) {
		const int direction = step.size() == 13 ? step[12] - '0' : -1;
		if (gbIsMultiplayer || MyPlayer == nullptr || MyPlayer->_pmode != PM_STAND || direction < 0 || direction >= 8) {
			LogInfo("autotest horizonface rejected: stand in single-player; direction 0-7");
		} else {
			StartStand(*MyPlayer, static_cast<Direction>(direction));
			LogInfo("autotest horizonface: {}", direction);
		}
	} else if (step.rfind("blockframe:", 0) == 0) {
		if (gbIsMultiplayer || leveltype == DTYPE_TOWN || MyPlayer == nullptr || !MyPlayer->_pBlockFlag || !MyPlayer->HasEquippedHorizon()) {
			LogInfo("autotest blockframe rejected: use an equipped Horizon in a single-player dungeon");
		} else {
			StartPlrBlock(*MyPlayer, MyPlayer->_pdir);
			if (MyPlayer->_pmode == PM_BLOCK)
				PendingBlockCapture = step.substr(11);
			else
				LogInfo("autotest blockframe rejected: native block mode not entered");
		}
	} else if (step.rfind("shot:", 0) == 0) {
		WriteShot(step.substr(5));
	} else if (step == "quit") {
		SDL_Event event {};
		event.type = SDL_QUIT;
		SDL_PushEvent(&event);
	}
}

void AutotestRayFrame(unsigned hand,unsigned family,uint64_t serial,unsigned muzzle,unsigned rotor,unsigned age,double x,double y,double ex,double ey,int pixels,int firstStep,int steps,int lastStep,int flashPixels)
{
    if(!RayRemaining||RayReady||hand>=2||RayLastSerial[hand]==serial) return;
    RayLastSerial[hand]=serial;RayReady=true;
    LogInfo("autotest rendered ray hand={} family={} serial={} muzzle={} rotor={} age={} start={},{} end={},{} pixels={} firstStep={} steps={} lastStep={} flashPixels={}",hand,family,serial,muzzle,rotor,age,x,y,ex,ey,pixels,firstStep,steps,lastStep,flashPixels);
}
void AutotestCaptureFrame()
{
    if(RayRemaining && RayReady){
        WriteIsoShot(RayPrefix+"-"+std::to_string(++RayCaptured)+".ppm",true);
        --RayRemaining;RayReady=false;
    }

	if (PendingBlockCapture.empty())
		return;
	if (MyPlayer != nullptr && MyPlayer->_pmode == PM_BLOCK) {
		WriteIsoShot(PendingBlockCapture, true);
		LogInfo("autotest blockframe captured: {}", PendingBlockCapture);
	} else {
		LogInfo("autotest blockframe failed: native block mode ended before capture");
	}
	PendingBlockCapture.clear();
}

} // namespace devilution::fp
#endif // _DEBUG
