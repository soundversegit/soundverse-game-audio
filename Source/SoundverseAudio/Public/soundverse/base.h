// base.h         the small pieces every sound is made of: noise, filters, a resonance, a phase, a level that glides.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace soundverse::base
{
constexpr int Block = 32;      // levels and pitches move once per block, in a straight line within it
constexpr float Tau = 6.28318530718f;

struct Voice { float Gain = 0.f, Pan = 0.f, Pitch = 1.f; };      // Pan -1 left .. 1 right, Pitch: 1 = standing still beside it (Doppler)

inline float Finite(float V, float Low, float High) { return std::isfinite(V) ? std::clamp(V, Low, High) : Low; }

/** How loud something is at a distance: full at Near metres and closer, half for every doubling, nothing at Far. */
inline float Fall(float Metres, float Near, float Far)
{
	if (!(Metres < Far)) { return 0.f; }
	const float Edge = 1.f - std::max(0.f, Metres - Near) / std::max(1.f, Far - Near);
	return std::min(1.f, Near / std::max(Metres, 0.1f)) * std::min(1.f, Edge * 3.f);
}

/** Pitch of something that comes closer at Ms metres a second. */
inline float Doppler(float Ms) { return 343.f / (343.f - std::clamp(Ms, -170.f, 170.f)); }

struct Noise
{
	uint32_t S = 0x9E3779B9u;
	float Next() { S ^= S << 13; S ^= S >> 17; S ^= S << 5; return static_cast<float>(static_cast<int32_t>(S)) * 4.6566129e-10f; }
	float Unit() { return 0.5f + 0.5f * Next(); }
};

struct Low
{
	float Y = 0.f, K = 0.1f;
	void Set(float Hz, float Rate) { K = 1.f - std::exp(-Tau * std::min(Hz, Rate * 0.45f) / Rate); }
	float Go(float X) { Y += K * (X - Y); return Y; }
};

/** Twice as steep: far-off rumble without the hiss on top. */
struct Low2
{
	Low A; float Y = 0.f;
	void Set(float Hz, float Rate) { A.Set(Hz, Rate); }
	float Go(float X) { A.Go(X); Y += A.K * (A.Y - Y); return Y; }
};

/** A resonance (state variable filter, stable up to a third of the rate). */
struct Ring
{
	float A = 0.f, B = 0.f, F = 0.1f, Q = 0.5f;
	void Set(float Hz, float Sharp, float Rate) { F = 2.f * std::sin(3.14159265f * std::min(Hz, Rate * 0.16f) / Rate); Q = 1.f / std::max(Sharp, 0.6f); }
	float Go(float X) { B += F * A; const float H = X - B - Q * A; A += F * H; return A; }      // the band
};

struct Phase
{
	float P = 0.f;
	bool Go(float Hz, float Rate) { P += Hz / Rate; if (P >= 1.f) { P -= std::floor(P); return true; } return false; }
	float Sin(float Times = 1.f) const { return std::sin(Tau * P * Times); }
};

/** A sawtooth without the whistling a computer makes of its steep edge. P = where in the turn (0..1), Step = how much of a turn one sample is. */
inline float Saw(float P, float Step)
{
	float Y = 2.f * P - 1.f;
	if (P < Step) { const float X = P / Step; Y -= 2.f * X - X * X - 1.f; } else if (P > 1.f - Step) { const float X = (P - 1.f) / Step; Y -= X * X + 2.f * X + 1.f; }
	return Y;
}

struct Glide
{
	float V = 0.f, Step = 0.f;
	void To(float Target, float Share) { Step = (Target - V) * Share / Block; }
	float Go() { V += Step; return V; }
};
} // namespace soundverse::base
