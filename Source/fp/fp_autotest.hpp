/**
 * @file fp/fp_autotest.hpp
 *
 * Debug-only scripted first-person run (see fp_autotest.cpp).
 */
#pragma once
#include <cstdint>

namespace devilution::fp {

#ifdef _DEBUG
/** @brief Runs the next scripted step, if FP_TEST_STEPS is set. Call once per game frame. */
void AutotestTick();
/** @brief Capture the fully drawn frame for a pending native-block visual fixture. */
void AutotestCaptureFrame();
/** @brief Records an actual rendered paid ray for exact-frame QA. */
void AutotestRayFrame(unsigned hand, unsigned family, uint64_t serial, unsigned muzzle, unsigned rotor, unsigned age, double x, double y, double ex, double ey, int pixels, int firstStep, int steps, int lastStep, int flashPixels);
#else
inline void AutotestTick() { }
inline void AutotestCaptureFrame() { }
#endif

} // namespace devilution::fp
