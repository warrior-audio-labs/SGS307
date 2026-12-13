#pragma once
#include <algorithm>
#include <cmath>

// Rack-free transfer logic for SGS 307 (design §7). Inputs are
// assumed sanitised by the caller; values are re-clamped here so the
// function is safe to unit-test standalone.

inline float applyTransfer307(float selected, float out0, float out10, bool breakpointOn, float breakIn, float breakOut) {
	float x = selected < 0.f ? 0.f : (selected > 10.f ? 10.f : selected);
	float y;
	if (!breakpointOn) {
		y = out0 + (out10 - out0) * (x / 10.f);
	} else if (x <= breakIn) {
		float frac = (breakIn > 1e-4f) ? x / breakIn : 0.f;
		frac = frac < 0.f ? 0.f : (frac > 1.f ? 1.f : frac);
		y = out0 + (breakOut - out0) * frac;
	} else {
		float denom = 10.f - breakIn;
		float frac = (denom > 1e-4f) ? (x - breakIn) / denom : 1.f;
		frac = frac < 0.f ? 0.f : (frac > 1.f ? 1.f : frac);
		y = breakOut + (out10 - breakOut) * frac;
	}
	if (!std::isfinite(y))
		return 0.f;
	return y < 0.f ? 0.f : (y > 10.f ? 10.f : y);
}
