#pragma once

#include <cstdint>

namespace devilution::fp {

enum class TouchPhase { Down, Motion, Up };

struct TouchLookDelta {
	float yaw = 0;
	float pitch = 0;
};

// One camera contact, identified independently of the movement stick and HUD contacts.
// SDL touch positions are normalized; sensitivity is independent of render resolution.
class TouchLookState {
public:
	bool Handle(TouchPhase phase, int64_t device, int64_t finger, float x, float y, bool allowed, bool inViewport)
	{
		if (!allowed)
			Suspend();
		if (active && device == ownerDevice && finger == ownerFinger) {
			if (phase == TouchPhase::Up) {
				active = false;
				suspended = false;
			} else if (phase == TouchPhase::Motion && !suspended) {
				pending.yaw += (x - lastX) * 6.2831853F; // full-width swipe = one turn
				pending.pitch -= (y - lastY) * 2.5F;
				lastX = x;
				lastY = y;
			}
			return true;
		}
		if (phase != TouchPhase::Down || active || !allowed || !inViewport)
			return false;
		active = true;
		suspended = false;
		ownerDevice = device;
		ownerFinger = finger;
		lastX = x;
		lastY = y;
		return true;
	}

	// Do not turn or issue an accidental UI tap when a menu opens during a drag.
	// Keep ownership until that finger lifts; a fresh down is needed to look again.
	void Suspend()
	{
		pending = {};
		if (active)
			suspended = true;
	}

	void Reset()
	{
		*this = {};
	}

	TouchLookDelta TakeDelta()
	{
		const auto delta = pending;
		pending = {};
		return delta;
	}

private:
	bool active = false;
	bool suspended = false;
	int64_t ownerDevice = 0;
	int64_t ownerFinger = 0;
	float lastX = 0;
	float lastY = 0;
	TouchLookDelta pending {};
};

} // namespace devilution::fp
