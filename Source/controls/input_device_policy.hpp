#pragma once

namespace devilution::controls {

// A touch or gamepad FPS camera still owns the logical crosshair, but does
// not need Android's physical mouse pointer capture.
constexpr bool PhysicalMouseCapture(bool gameplayLook, bool keyboardMouse, bool focused)
{
    return gameplayLook && keyboardMouse && focused;
}

// A physical key/mouse event and real touch must never be treated as a
// simulated gamepad mouse movement merely because a stick is still held.
constexpr bool KeepSimulatedMode(bool gamepadEvent, bool simulatedMouse)
{
    return gamepadEvent && simulatedMouse;
}

} // namespace devilution::controls
