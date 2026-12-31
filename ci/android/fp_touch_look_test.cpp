#include "fp/fp_touch_look.hpp"
#include "controls/input_device_policy.hpp"
#include <cassert>
#include <cmath>

using namespace devilution::fp;

static bool Near(float a, float b) { return std::abs(a - b) < 0.0001F; }

using namespace devilution::controls;
static_assert(PhysicalMouseCapture(true, true, true));
static_assert(!PhysicalMouseCapture(true, false, true)); // touch / controller
static_assert(!PhysicalMouseCapture(false, true, true)); // menu / ISO
static_assert(!PhysicalMouseCapture(true, true, false)); // focus loss
static_assert(!KeepSimulatedMode(false, true)); // real KBM/touch wins over held stick
static_assert(KeepSimulatedMode(true, true));
static_assert(!KeepSimulatedMode(true, false));

int main()
{
	TouchLookState look;
	assert(!look.Handle(TouchPhase::Down, 1, 1, 0.1F, 0.9F, true, false)); // HUD
	assert(!look.Handle(TouchPhase::Down, 1, 1, 0.6F, 0.3F, false, true)); // UI / ISO
	assert(look.Handle(TouchPhase::Down, 1, 2, 0.6F, 0.3F, true, true));
	assert(!look.Handle(TouchPhase::Motion, 1, 1, 0.8F, 0.4F, true, true)); // joystick
	assert(!look.Handle(TouchPhase::Motion, 2, 2, 0.8F, 0.4F, true, true)); // other device
	assert(look.Handle(TouchPhase::Motion, 1, 2, 0.7F, 0.2F, true, true));
	assert(!look.Handle(TouchPhase::Up, 1, 1, 0.8F, 0.4F, true, true)); // joystick lift
	auto delta = look.TakeDelta();
	assert(Near(delta.yaw, 0.6283185F) && Near(delta.pitch, 0.25F));
	assert(Near(look.TakeDelta().yaw, 0));
	assert(look.Handle(TouchPhase::Motion, 1, 2, 0.8F, 0.2F, true, false)); // drag crosses HUD
	assert(look.Handle(TouchPhase::Up, 1, 2, 0.8F, 0.2F, true, false));
	assert(Near(look.TakeDelta().yaw, 0.6283185F)); // final frame motion not lost
	assert(look.Handle(TouchPhase::Down, 1, 2, 0.4F, 0.2F, true, true));
	assert(look.Handle(TouchPhase::Motion, 1, 2, 0.5F, 0.2F, true, true));
	look.Suspend(); // panel opens or FPS disabled
	assert(Near(look.TakeDelta().yaw, 0));
	assert(look.Handle(TouchPhase::Motion, 1, 2, 0.9F, 0.2F, true, true));
	assert(Near(look.TakeDelta().yaw, 0)); // no jump after menu closes
	assert(look.Handle(TouchPhase::Up, 1, 2, 0.9F, 0.2F, false, true));
	assert(look.Handle(TouchPhase::Down, 1, 3, 0.5F, 0.5F, true, true));
	look.Reset(); // focus loss / cancellation
	assert(!look.Handle(TouchPhase::Motion, 1, 3, 0.6F, 0.6F, true, true));
	assert(look.Handle(TouchPhase::Down, 1, 4, 0.5F, 0.5F, true, true));
}
