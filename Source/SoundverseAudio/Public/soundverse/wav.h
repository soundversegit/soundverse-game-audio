// wav.h          reads and writes plain WAV files, so that anybody can put their own recordings in without another library.
//                Reads 16, 24 and 32 bit whole numbers and 32 bit floats, one or two channels; keeps them as 16 bit.
#pragma once

#include "clip.h"

namespace soundverse
{
/** False, and To untouched, when this is not a WAV file it can read. */
inline bool ReadWav(const uint8_t* P, size_t Size, base::Clip& To)
{
	const auto U16 = [P](size_t At) { return static_cast<uint32_t>(P[At]) | static_cast<uint32_t>(P[At + 1]) << 8; };
	const auto U32 = [&U16](size_t At) { return U16(At) | U16(At + 2) << 16; };
	if (!P || Size < 44 || std::memcmp(P, "RIFF", 4) != 0 || std::memcmp(P + 8, "WAVE", 4) != 0) { return false; }
	uint32_t Kind = 0, Channels = 0, Rate = 0, Bits = 0;
	for (size_t At = 12; At + 8 <= Size; )
	{
		const size_t Long = U32(At + 4), Body = At + 8;
		if (std::memcmp(P + At, "fmt ", 4) == 0 && Long >= 16 && Body + Long <= Size)
		{
			Kind = U16(Body); Channels = U16(Body + 2); Rate = U32(Body + 4); Bits = U16(Body + 14);
			if (Kind == 0xFFFE && Long >= 26) { Kind = U16(Body + 24); }      // the long form says what it is further down
		}
		else if (std::memcmp(P + At, "data", 4) == 0)
		{
			const bool bWhole = Kind == 1 && (Bits == 16 || Bits == 24 || Bits == 32), bFloat = Kind == 3 && Bits == 32;
			if ((!bWhole && !bFloat) || Channels < 1 || Channels > 2 || Rate < 8000 || Rate > 192000) { return false; }
			const size_t One = Bits / 8, Count = std::min(Long, Size - Body) / One / Channels * Channels;
			if (Count < 2 * Channels) { return false; }
			base::Clip C;
			C.Channels = static_cast<int>(Channels); C.Rate = static_cast<float>(Rate); C.Data.resize(Count);
			for (size_t I = 0; I < Count; ++I)
			{
				const size_t X = Body + I * One;
				if (bFloat) { float V; std::memcpy(&V, P + X, 4); C.Data[I] = static_cast<int16_t>(std::lround((std::isfinite(V) ? std::clamp(V, -1.f, 1.f) : 0.f) * 32767.f)); }
				else { C.Data[I] = static_cast<int16_t>(U16(X + One - 2)); }      // the two highest bytes
			}
			To = std::move(C);
			return true;
		}
		At = Body + Long + (Long & 1);
	}
	return false;
}

/** Frames of left, right, left, right ... as a 16 bit WAV file. */
inline std::vector<uint8_t> WriteWav(const float* In, int Frames, int Channels, int Rate)
{
	const uint32_t Bytes = static_cast<uint32_t>(Frames) * static_cast<uint32_t>(Channels) * 2u;
	std::vector<uint8_t> Out; Out.reserve(44 + Bytes);
	const auto Put = [&Out](uint32_t V, int N) { for (int I = 0; I < N; ++I) { Out.push_back(static_cast<uint8_t>(V >> (8 * I))); } };
	const auto Word = [&Out](const char* W) { Out.insert(Out.end(), W, W + 4); };
	Word("RIFF"); Put(36 + Bytes, 4); Word("WAVE"); Word("fmt "); Put(16, 4); Put(1, 2); Put(static_cast<uint32_t>(Channels), 2); Put(static_cast<uint32_t>(Rate), 4);
	Put(static_cast<uint32_t>(Rate * Channels * 2), 4); Put(static_cast<uint32_t>(Channels * 2), 2); Put(16, 2); Word("data"); Put(Bytes, 4);
	for (int I = 0; I < Frames * Channels; ++I) { Put(static_cast<uint16_t>(static_cast<int16_t>(std::lround(std::clamp(In[I], -1.f, 1.f) * 32767.f))), 2); }
	return Out;
}
} // namespace soundverse
