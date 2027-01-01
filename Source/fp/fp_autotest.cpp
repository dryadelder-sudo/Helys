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
 *   lua:CODE          run a Lua console line (CODE may contain ':' but not ';')
 *   shot:PATH         render the first-person view into a PPM file
 *   iso:PATH          save the previous frame as drawn by the original view (switch it on a few frames earlier)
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
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <thread>
#include <vector>

#include <SDL.h>

#include "diablo.h"
#include "engine/dx.h"
#include "engine/palette.h"
#include "engine/surface.hpp"
#include "fp/fp_view.hpp"
#include "lua/repl.hpp"
#include "levels/gendung.h"
#include "game_mode.hpp"
#include "gmenu.h"
#include "options.h"
#include "player.h"
#include "utils/log.hpp"
#include "utils/ui_fwd.h"

namespace devilution::fp {

namespace {

constexpr int WarmupFrames = 45;

std::vector<std::string> Steps;
size_t NextStep = 0;
int Frame = 0;
int WaitFrames = 0;
int BenchFrames = 0;
int BenchTotal = 0;
std::string PendingBlockCapture;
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
                token == "left" ? SDLK_LEFT : token == "right" ? SDLK_RIGHT : SDLK_UNKNOWN;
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
            token == "[" ? SDLK_LEFTBRACKET : token == "]" ? SDLK_RIGHTBRACKET : SDLK_UNKNOWN;
        if (key != SDLK_UNKNOWN) {
            PushMenuKey(key);
            LogInfo("autotest key: {}", token);
        } else {
            LogInfo("autotest unknown game key: {}", token);
        }
    } else if (step == "state") {
        LogInfo("autotest state: menu={} overcharge={}", gmenu_is_active(), *GetOptions().Gameplay.helysOvercharge);
	} else if (step.rfind("bench:", 0) == 0) {
		BenchTotal = BenchFrames = std::atoi(step.c_str() + 6);
		BenchStart = SDL_GetTicks();
	} else if (step.rfind("iso:", 0) == 0) {
		WriteIsoShot(step.substr(4));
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

void AutotestCaptureFrame()
{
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
