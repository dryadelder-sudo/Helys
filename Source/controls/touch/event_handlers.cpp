#include "player.h"
#include "controls/touch/event_handlers.h"

#ifdef USE_SDL3
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_version.h>
#else
#include <SDL.h>
#endif

#include "automap.h"
#include "control/control.hpp"
#include "controls/plrctrls.h"
#include "controls/control_mode.hpp"
#include "cursor.h"
#include "diablo.h"
#include "engine/render/primitive_render.hpp"
#include "engine/render/scrollrt.h"
#include "game_mode.hpp"
#include "fp/fp_controls.hpp"
#include "fp/fp_view.hpp"
#include "gmenu.h"
#include "inv.h"
#include "panels/spell_book.hpp"
#include "panels/spell_list.hpp"
#include "qol/stash.h"
#include "stores.h"
#include "utils/is_of.hpp"
#include "utils/sdl_compat.h"
#include "utils/ui_fwd.h"

namespace devilution {

namespace {

#if SDL_VERSION_ATLEAST(2, 0, 0)
using SdlEventType = uint16_t;
#else
using SdlEventType = uint8_t;
#endif

VirtualGamepadEventHandler Handler(&VirtualGamepadState);
bool OverchargeFingerOwned = false;
SDL_FingerID OverchargeFinger {};

Point ScaleToScreenCoordinates(float x, float y)
{
	return Point {
		(int)round(x * gnScreenWidth),
		(int)round(y * gnScreenHeight)
	};
}

constexpr bool IsFingerDown(const SDL_Event &event)
{
	return event.type == SDL_EVENT_FINGER_DOWN;
}

constexpr bool IsFingerUp(const SDL_Event &event)
{
	return event.type == SDL_EVENT_FINGER_UP;
}

constexpr bool IsFingerMotion(const SDL_Event &event)
{
	return event.type == SDL_EVENT_FINGER_MOTION;
}

constexpr SDL_FingerID FingerId(const SDL_TouchFingerEvent &event)
{
#ifdef USE_SDL3
	return event.fingerID;
#else
	return event.fingerId;
#endif
}

void SimulateMouseMovement(const SDL_Event &event)
{
	const Point position = ScaleToScreenCoordinates(event.tfinger.x, event.tfinger.y);

	const bool isInMainPanel = GetMainPanel().contains(position);
	const bool isInLeftPanel = GetLeftPanel().contains(position);
	const bool isInRightPanel = GetRightPanel().contains(position);
	if (IsStashOpen) {
		if (!SpellSelectFlag && !isInMainPanel && !isInLeftPanel && !isInRightPanel)
			return;
	} else if (invflag) {
		if (!SpellSelectFlag && !isInMainPanel && !isInRightPanel)
			return;
	}

	MousePosition = position;

	SetPointAndClick(true);

	InvalidateInventorySlot();
}

bool HandleGameMenuInteraction(const SDL_Event &event)
{
	if (!gmenu_is_active())
		return false;
	if (IsFingerDown(event) && gmenu_left_mouse(true))
		return true;
	if (IsFingerMotion(event) && gmenu_on_mouse_move())
		return true;
	return IsFingerUp(event) && gmenu_left_mouse(false);
}

bool HandleStoreInteraction(const SDL_Event &event)
{
	if (!IsPlayerInStore())
		return false;
	if (IsFingerDown(event))
		CheckStoreBtn();
	return true;
}

void HandleSpellBookInteraction(const SDL_Event &event)
{
	if (!SpellbookFlag)
		return;

	if (IsFingerUp(event))
		CheckSBook();
}

bool HandleSpeedBookInteraction(const SDL_Event &event)
{
	if (!SpellSelectFlag)
		return false;
	if (IsFingerUp(event))
		SetSpell();
	return true;
}

void HandleBottomPanelInteraction(const SDL_Event &event)
{
	if (!gbRunGame || !MyPlayer->HoldItem.isEmpty())
		return;

	ResetMainPanelButtons();

	if (!IsFingerUp(event)) {
		SpellSelectFlag = true;
		CheckMainPanelButton();
		SpellSelectFlag = false;
	} else {
		CheckMainPanelButton();
		if (MainPanelButtonDown)
			CheckMainPanelButtonUp();
	}
}

void HandleCharacterPanelInteraction(const SDL_Event &event)
{
	if (!CharFlag)
		return;

	if (IsFingerDown(event))
		CheckChrBtns();
	else if (IsFingerUp(event) && CharPanelButtonActive)
		ReleaseChrBtns(false);
}

void HandleStashPanelInteraction(const SDL_Event &event)
{
	if (!IsStashOpen || !MyPlayer->HoldItem.isEmpty())
		return;

	if (!IsFingerUp(event)) {
		CheckStashButtonPress(MousePosition);
	} else {
		CheckStashButtonRelease(MousePosition);
	}
}

SdlEventType GetDeactivateEventType()
{
	static const SdlEventType customEventType = SDL_RegisterEvents(1);
	return customEventType;
}

bool IsDeactivateEvent(const SDL_Event &event)
{
	return event.type == GetDeactivateEventType();
}

} // namespace

bool HandleTouchEvent(const SDL_Event &event)
{
	SetPointAndClick(false);

	// Drop camera ownership on deactivation or actual focus loss, not on unrelated finger lifts.
	if (IsDeactivateEvent(event)
#ifdef USE_SDL3
	    || event.type == SDL_EVENT_WINDOW_FOCUS_LOST
#else
	    || (event.type == SDL_WINDOWEVENT && event.window.event == SDL_WINDOWEVENT_FOCUS_LOST)
#endif
	) {
        fp::ResetTouchLook();
        OverchargeFingerOwned = false;
#ifdef __ANDROID__
        if (!IsDeactivateEvent(event)) {
            const bool active = VirtualGamepadState.isActive;
            DeactivateVirtualGamepad();
            if (active) ActivateVirtualGamepad();
            fp::ReleaseInput();
            ControllerActionHeld = GameActionType_NONE;
            LastPlayerAction = PlayerActionType::None;
        }
#endif
    }

#ifdef __ANDROID__
    // A real finger-down can switch back from a physical device. Clear old
    // held weapon triggers before the new touch handler claims the contact.
    if (ControlDevice != ControlTypes::VirtualGamepad) {
        if (IsFingerDown(event)) {
            ClearHelysFirearmInput();
            ControllerActionHeld = GameActionType_NONE;
            LastPlayerAction = PlayerActionType::None;
            DetectInputMethod(event, { ControllerButton_NONE, false });
        } else if (IsFingerUp(event) || IsFingerMotion(event)) {
            // A stale finger from the previous touch session cannot steal
            // input mode back from the physical mouse or keyboard.
            return true;
        }
    }
#endif

    // The slider captures only its initiating finger, never the joystick/look fingers.
    if (OverchargeFingerOwned && (IsFingerUp(event) || IsFingerMotion(event)) && FingerId(event.tfinger) == OverchargeFinger) {
        if (IsFingerUp(event)) OverchargeFingerOwned = false;
        else SelectOverchargeHudAt(ScaleToScreenCoordinates(event.tfinger.x, event.tfinger.y), true);
        return true;
    }
    if (IsFingerDown(event) && !OverchargeFingerOwned && SelectOverchargeHudAt(ScaleToScreenCoordinates(event.tfinger.x, event.tfinger.y))) {
        OverchargeFingerOwned = true;
        OverchargeFinger = FingerId(event.tfinger);
        return true;
    }
    // The joystick and HUD get first refusal, including their captured finger's motion/up.
	if (Handler.Handle(event)) {
		return false;
	}

	if (!IsFingerDown(event) && !IsFingerUp(event) && !IsFingerMotion(event)) {
		return false;
	}

	const Point position = ScaleToScreenCoordinates(event.tfinger.x, event.tfinger.y);
	const bool inViewport = position.y >= 0 && position.y < gnViewportHeight && !GetMainPanel().contains(position);
	const bool canLook = gbRunGame && VirtualGamepadState.isActive && AutomapAllowsTouchLook() && fp::IsMouseLookActive();
	if (fp::HandleTouchLook(event, canLook, inViewport)) {
		DetectInputMethod(event, { ControllerButton_NONE, IsFingerUp(event) });
		fp::PinMouseToCrosshair();
		return true;
	}

	SimulateMouseMovement(event);

	if (HandleGameMenuInteraction(event))
		return false;

	if (HandleStoreInteraction(event))
		return false;

	if (HandleSpeedBookInteraction(event))
		return false;

	HandleSpellBookInteraction(event);
	HandleBottomPanelInteraction(event);
	HandleCharacterPanelInteraction(event);
	HandleStashPanelInteraction(event);
	return false;
}

void DeactivateTouchEventHandlers()
{
	SDL_Event event;
	event.type = GetDeactivateEventType();
	HandleTouchEvent(event);
}

bool VirtualGamepadEventHandler::Handle(const SDL_Event &event)
{
    // Reset edge flags even when a different finger/button owns this event.
    auto &pad = VirtualGamepadState;
    for (auto *button : {&pad.primaryActionButton,&pad.secondaryActionButton,&pad.spellActionButton,&pad.cancelButton,&pad.healthButton,&pad.manaButton})
        button->didStateChange = false;
    if (IsDeactivateEvent(event)) {
        for (auto &zoom : helysZoomTouch) zoom = false;
        ClearHelysFirearmInput();
        if (ControllerActionHeld == GameActionType_HELYS_TOUCH_ATTACK) {
            ControllerActionHeld = GameActionType_NONE;
            LastPlayerAction = PlayerActionType::None;
        }
    }
	if (!IsDeactivateEvent(event)) {
		if (!VirtualGamepadState.isActive || (!IsFingerDown(event) && !IsFingerUp(event) && !IsFingerMotion(event))) {
			VirtualGamepadState.primaryActionButton.didStateChange = false;
			VirtualGamepadState.secondaryActionButton.didStateChange = false;
			VirtualGamepadState.spellActionButton.didStateChange = false;
			VirtualGamepadState.cancelButton.didStateChange = false;
			return false;
		}
	}

	if (charMenuButtonEventHandler.Handle(event))
		return true;

	if (questsMenuButtonEventHandler.Handle(event))
		return true;

	if (inventoryMenuButtonEventHandler.Handle(event))
		return true;

	if (mapMenuButtonEventHandler.Handle(event))
		return true;

	if (directionPadEventHandler.Handle(event))
		return true;

	if (leveltype != DTYPE_TOWN && standButtonEventHandler.Handle(event))
		return true;

	// Each finger owns exactly one attack hand. No fallback to a UI action
	// or to the other hand, even if the equipped weapon changes.
	for (unsigned hand = 0; hand < 2; ++hand) {
		auto &handler = hand == 0 ? helysLeftAttackHandler : helysRightAttackHandler;
		if (!handler.Handle(event))
			continue;
		if (IsFingerDown(event) && HelysTouchAttackAvailable(hand)) {
			if (MyPlayer->HasFirearm()) {
				SetHelysFirearmButton(hand == 1, true);
			} else {
				fp::PinMouseToCrosshair();
				LastPlayerAction = PlayerActionType::None;
				if (!GetMainPanel().contains(MousePosition)) {
					ClickAtCursor();
					if (LastPlayerAction == PlayerActionType::Attack)
						ControllerActionHeld = GameActionType_HELYS_TOUCH_ATTACK;
				}
			}
		} else if (IsFingerMotion(event) && pad.helysAttackButtons[hand].didStateChange
		    && pad.helysAttackButtons[hand].isHeld) {
			// A finger that left its trigger must lift before firing again.
			pad.helysAttackButtons[hand].isHeld = false;
		} else if (IsFingerUp(event) || !pad.helysAttackButtons[hand].isHeld) {
			SetHelysFirearmButton(hand == 1, false);
			if (hand == 1 && ControllerActionHeld == GameActionType_HELYS_TOUCH_ATTACK) {
				ControllerActionHeld = GameActionType_NONE;
				LastPlayerAction = PlayerActionType::None;
			}
		}
		return true;
	}

    for (unsigned i=0;i<2;++i) {
        auto &handler = i==0 ? helysLeftContextHandler : helysRightContextHandler;
        if (!handler.Handle(event)) continue;
        if (IsFingerDown(event)) {
            switch (HelysTouchSlot(i)) {
            case HelysTouchAction::LeftMotor: ToggleHelysMotor(0); break;
            case HelysTouchAction::RightMotor: ToggleHelysMotor(1); break;
            case HelysTouchAction::Zoom: helysZoomTouch[i] = SetHelysZoom(true); break;
            default: break;
            }
        } else if (helysZoomTouch[i] && (IsFingerUp(event) || !pad.HelysContextButton(i).isHeld)) {
            SetHelysZoom(false);
            helysZoomTouch[i] = false;
        }
        return true;
    }

	if (primaryActionButtonEventHandler.Handle(event))
		return true;

	if (secondaryActionButtonEventHandler.Handle(event))
		return true;

	if (spellActionButtonEventHandler.Handle(event))
		return true;

	if (cancelButtonEventHandler.Handle(event))
		return true;

	if (healthButtonEventHandler.Handle(event))
		return true;

	if (manaButtonEventHandler.Handle(event))
		return true;

	return false;
}

bool VirtualDirectionPadEventHandler::Handle(const SDL_Event &event)
{
	if (IsDeactivateEvent(event)) {
		isActive = false;
		return false;
	}

	if (IsFingerDown(event)) return HandleFingerDown(event.tfinger);
	if (IsFingerUp(event)) return HandleFingerUp(event.tfinger);
	if (IsFingerMotion(event)) return HandleFingerMotion(event.tfinger);
	return false;
}

bool VirtualDirectionPadEventHandler::HandleFingerDown(const SDL_TouchFingerEvent &event)
{
	if (isActive)
		return false;

	const float x = event.x;
	const float y = event.y;

	const Point touchCoordinates = ScaleToScreenCoordinates(x, y);
	if (!virtualDirectionPad->area.contains(touchCoordinates))
		return false;

	virtualDirectionPad->UpdatePosition(touchCoordinates);
	activeFinger = FingerId(event);
	isActive = true;
	return true;
}

bool VirtualDirectionPadEventHandler::HandleFingerUp(const SDL_TouchFingerEvent &event)
{
	if (!isActive || FingerId(event) != activeFinger)
		return false;

	const Point position = virtualDirectionPad->area.position;
	virtualDirectionPad->UpdatePosition(position);
	isActive = false;
	return true;
}

bool VirtualDirectionPadEventHandler::HandleFingerMotion(const SDL_TouchFingerEvent &event)
{
	if (!isActive || FingerId(event) != activeFinger)
		return false;

	const float x = event.x;
	const float y = event.y;

	const Point touchCoordinates = ScaleToScreenCoordinates(x, y);
	virtualDirectionPad->UpdatePosition(touchCoordinates);
	return true;
}

bool VirtualButtonEventHandler::Handle(const SDL_Event &event)
{
	if (IsDeactivateEvent(event)) {
		isActive = false;
		return false;
	}

	if (!virtualButton->isUsable() && !isActive) {
		virtualButton->didStateChange = virtualButton->isHeld;
		virtualButton->isHeld = false;
		return false;
	}

	virtualButton->didStateChange = false;

	if (IsFingerDown(event)) return HandleFingerDown(event.tfinger);
	if (IsFingerUp(event)) return HandleFingerUp(event.tfinger);
	if (IsFingerMotion(event)) return HandleFingerMotion(event.tfinger);
	return false;
}

bool VirtualButtonEventHandler::HandleFingerDown(const SDL_TouchFingerEvent &event)
{
	if (isActive)
		return false;

	const float x = event.x;
	const float y = event.y;

	const Point touchCoordinates = ScaleToScreenCoordinates(x, y);
	if (!virtualButton->contains(touchCoordinates))
		return false;

	if (toggles)
		virtualButton->isHeld = !virtualButton->isHeld;
	else
		virtualButton->isHeld = true;

	virtualButton->didStateChange = true;
	activeFinger = FingerId(event);
	isActive = true;
	return true;
}

bool VirtualButtonEventHandler::HandleFingerUp(const SDL_TouchFingerEvent &event)
{
	if (!isActive || FingerId(event) != activeFinger)
		return false;

	if (!toggles) {
		if (virtualButton->isHeld)
			virtualButton->didStateChange = true;
		virtualButton->isHeld = false;
	}

	isActive = false;
	return true;
}

bool VirtualButtonEventHandler::HandleFingerMotion(const SDL_TouchFingerEvent &event)
{
	if (!isActive || FingerId(event) != activeFinger)
		return false;

	if (toggles)
		return true;

	const float x = event.x;
	const float y = event.y;
	const Point touchCoordinates = ScaleToScreenCoordinates(x, y);

	const bool wasHeld = virtualButton->isHeld;
	virtualButton->isHeld = virtualButton->contains(touchCoordinates);
	virtualButton->didStateChange = virtualButton->isHeld != wasHeld;

	return true;
}

} // namespace devilution
