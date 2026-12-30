// clip.h         a recording of your own in memory. wav.h reads files into it.
#pragma once

#include <cmath>
#include <cstdint>
#include <vector>

namespace soundverse::base
{
struct Clip
{
	int Channels = 1;
	bool bLoop = false;
	float Rate = 32000.f;
	std::vector<int16_t> Data;

	int Frames() const { return static_cast<int>(Data.size()) / Channels; }
	/** Between two samples in a straight line; silence off either end. */
	float At(double Pos, int Side) const
	{
		const int I = static_cast<int>(std::floor(Pos)), N = Frames(), C = Channels == 2 ? Side : 0;
		if (I < 0 || I + 1 >= N) { return 0.f; }
		const float F = static_cast<float>(Pos - I), A = Data[static_cast<size_t>(I) * Channels + C], B = Data[static_cast<size_t>(I + 1) * Channels + C];
		return (A + (B - A) * F) * (1.f / 32768.f);
	}
};
} // namespace soundverse::base
