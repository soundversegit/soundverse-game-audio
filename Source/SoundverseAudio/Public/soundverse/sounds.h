// sounds.h       a hundred sound effects that are free, for ever and offline: no key, no download, nothing recorded. Each one is
//                worked out sample by sample, so rain never loops and no two crashes are the same.
//
//                    Sound.Play(Sound.Named("Rain"), { .Gain = 0.5f });
//
//                Weather, motors and the like go on until you stop them; a shot, a bark or a coin ends by itself: Ends(Kind).
//                The whole list is in effects.h, with ninety of the hundred; the first ten are here. Every other sound effect is
//                made by Soundverse: cloud.h, with your own API key and a monthly plan.
#pragma once

#include "effects.h"

#include <array>
#include <cstring>

namespace soundverse::sounds
{
inline constexpr std::array<const char*, Count> Names = [] { std::array<const char*, Count> N{}; for (int I = 0; I < Count; ++I) { N[I] = All[I].Name; } return N; }();

/** What the engine says about a sound that is not one of the hundred, and what the relay answers when it has no key. */
inline constexpr const char* NeedsKey = "needs a Soundverse API key with a monthly plan: a hundred sound effects are free, every other sound is made by Soundverse. Choose a plan at https://platform.soundverse.ai/enterprise-platform/plans, then ask for the sound through cloud.h (docs/game-engine.md)";

/** -1 = not one of the hundred. */
inline int Find(const char* Name) { for (int I = 0; Name && I < Count; ++I) { if (std::strcmp(Names[I], Name) == 0) { return I; } } return -1; }

/** One of the hundred, sounding. One channel. Nothing is allocated after it is made. */
class One
{
public:
	One(Kind InKind, float InPitch, uint32_t Seed) : K(InKind), Pitch(base::Finite(InPitch, 0.25f, 4.f)) { N.S = Seed ? Seed : 1u; Gust = 0.4f; if (K > Kind::Crash) { Other.Start(K, Pitch, Seed); } }
	bool Done() const { return K > Kind::Crash ? Other.Done() : (K == Kind::Horn && T > 0.72f) || (K == Kind::Crash && T > 1.6f); }
	void Render(float* Out, int Frames, float Rate)
	{
		if (K > Kind::Crash) { Other.Render(Out, Frames, Rate); return; }
		for (int I = 0; I < Frames; ++I)
		{
			if (Left <= 0) { Begin(Rate); Left = base::Block; }
			--Left; Out[I] = Done() ? 0.f : Go(Rate); T += 1.f / Rate;
		}
	}
private:
	void Begin(float Rate)
	{
		const float Dt = base::Block / Rate;
		switch (K)
		{
		case Kind::Rain: A.Set(900.f, Rate); B.Set(9000.f, Rate); R[0].Set(2600.f * Pitch, 12.f, Rate); R[1].Set(4100.f * Pitch, 12.f, Rate); break;
		case Kind::Wind:
			if (N.Unit() < Dt * 0.6f) { GustTo = N.Unit(); }
			Gust += (GustTo - Gust) * std::min(1.f, Dt * 0.9f);
			R[0].Set((220.f + 620.f * Gust) * Pitch, 1.6f, Rate); A.Set(900.f * Pitch, Rate); break;
		case Kind::Waves: A.Set(500.f * Pitch, Rate); B.Set(2800.f * Pitch, Rate); break;
		case Kind::Crowd:
			A.Set(1900.f, Rate);
			for (int I = 0; I < 3; ++I)
			{
				const float Vowel[3] = { 420.f, 700.f, 1250.f };
				if (bFresh || N.Unit() < Dt * 5.f) { SylTo[I] = N.Unit() * N.Unit(); R[I].Set(Vowel[I] * (0.75f + 0.5f * N.Unit()) * Pitch, 4.f, Rate); }
				Syl[I] += (SylTo[I] - Syl[I]) * std::min(1.f, Dt * 14.f);
			}
			break;
		case Kind::Engine: R[0].Set(170.f * Pitch, 1.4f, Rate); A.Set(1300.f, Rate); B.Set(2500.f, Rate); break;
		case Kind::Train: A.Set(270.f, Rate); R[0].Set(420.f, 5.f, Rate); break;
		case Kind::Helicopter: A.Set(700.f, Rate); break;
		case Kind::Horn: A.Set(2600.f, Rate); break;
		case Kind::Crash:
			A.Set(130.f, Rate);
			if (bFresh) { const float Hz[4] = { 210.f, 480.f, 1130.f, 2350.f }; for (int I = 0; I < 4; ++I) { R[I].Set(Hz[I] * Pitch * (0.85f + 0.3f * N.Unit()), 9.f, Rate); } }
			break;
		default: break;
		}
		bFresh = false;
	}
	float Go(float Rate)
	{
		const float X = N.Next(), Y = N.Next();
		switch (K)
		{
		case Kind::Rain:
		{
			// A sheet of small drops, and single ones that ring on tin and leaves.
			const float Sheet = B.Go(X) - A.Go(X), Tick = N.Unit() < 380.f / Rate ? 1.f : 0.f;
			return Sheet * 0.3f + A.Y * 0.32f + 0.2f * (R[0].Go(Tick * Y * 5.f) + R[1].Go(Tick * X * 5.f));
		}
		case Kind::Wind: return A.Go(R[0].Go(X)) * (0.25f + 0.75f * Gust) * 0.65f;
		case Kind::Waves:
		{
			// Two sets of waves that never quite line up: they rise slowly, break, and hiss back over the sand.
			P1.Go(1.f / 8.7f, Rate); P2.Go(1.f / 11.9f, Rate);
			const float Deep = A.Go(X), Hiss = B.Go(Y) - A.Y * 0.5f;
			return (Deep * 2.4f * Swell(P1.P) + Hiss * 0.12f * Swell(P2.P)) * 0.7f;
		}
		case Kind::Crickets:
		{
			P1.Go(4600.f * Pitch, Rate); P2.Go(1.f / 0.8f, Rate);
			return P2.P < 0.45f ? P1.Sin() * (0.5f - 0.5f * std::cos(base::Tau * std::fmod(P2.P / 0.45f * 9.f, 1.f))) * 0.12f : 0.f;
		}
		case Kind::Crowd: return A.Go(R[0].Go(X) * Syl[0] + R[1].Go(Y) * Syl[1] + 0.6f * R[2].Go(X) * Syl[2]) * 0.6f;      // people talking over each other: the words can't be made out
		case Kind::Engine:
		{
			// Four cylinders: two strokes a turn, each a steep push that dies away, and no two the same.
			if (P1.Go(1500.f / 60.f * 2.f * Pitch, Rate)) { Beat = 1.f - 0.15f * N.Unit() * 0.7f; }
			const float Push = std::exp(-7.f * P1.P) * (1.f - std::exp(-90.f * P1.P));
			const float S = B.Go(Beat * (Push * 1.6f - 0.22f) + X * Push * 0.42f);
			return std::tanh((0.9f * R[0].Go(S) + 0.6f * A.Go(S)) * 1.1f) * 0.5f;
		}
		case Kind::Train:
		{
			// Four axles pass a rail joint in a fixed rhythm: two close together, a gap, two more. 15 metres a second, rails of 13 m.
			if (P1.Go(15.f / 13.f * 8.f * Pitch, Rate)) { Axle = (Axle + 1) & 7; if (Axle == 0 || Axle == 1 || Axle == 4 || Axle == 5) { Beat = 1.f; } }
			Beat *= 1.f - 55.f / Rate; P2.Go(605.f * Pitch, Rate);
			const float Motors = (P2.Sin() + 0.5f * P2.Sin(2.f) + 0.25f * P2.Sin(5.f)) * 0.06f;
			return std::tanh(A.Go(X) * 2.2f + Motors + R[0].Go(Y * Beat) * 1.6f) * 0.6f;
		}
		case Kind::Helicopter:
		{
			P1.Go(17.f * Pitch, Rate);
			const float Slap = std::exp(-9.f * P1.P) * (1.f - std::exp(-80.f * P1.P));
			return (A.Go(X * (0.25f + 1.6f * Slap)) * 2.2f + Slap * 0.5f * std::sin(base::Tau * 62.f * P1.P / 17.f)) * 0.6f;
		}
		case Kind::Horn:
		{
			// A steel disc hitting its stop: a sine driven hard on one side, twice.
			P1.Go(420.f * Pitch, Rate); P2.Go(528.f * Pitch, Rate);
			const float Env = std::min(1.f, T / 0.015f) * std::clamp((0.72f - T) / 0.1f, 0.f, 1.f);
			return A.Go(0.6f * (std::tanh(3.f * P1.Sin() + 1.1f) + std::tanh(3.f * P2.Sin() + 1.1f) - 0.7f)) * Env * 0.4f;
		}
		case Kind::Crash:
		{
			// The thud, the sheet metal ringing, the glass coming down.
			const float Hit = std::min(1.f, T / 0.002f) * std::exp(-T * 28.f);
			float S = 11.f * A.Go(X) * std::exp(-T * 9.f);
			for (int I = 0; I < 4; ++I) { S += 1.6f * R[I].Go(X * Hit) * std::exp(-T * (3.f + static_cast<float>(I))); }
			if (T > 0.12f && N.Unit() < 60.f / Rate * std::exp(-(T - 0.12f) * 4.f)) { S += 0.5f * X; }
			return std::tanh(S) * 0.8f * std::clamp((1.6f - T) * 5.f, 0.f, 1.f);
		}
		default: return 0.f;
		}
	}
	static float Swell(float P) { return P < 0.55f ? 0.12f + 0.5f * P * P / 0.3025f : 0.12f + 0.88f * std::exp(-6.f * (P - 0.55f)) * std::min(1.f, 0.57f + (P - 0.55f) * 20.f) * (1.f - (P - 0.55f) / 0.45f); }

	Kind K; float Pitch, T = 0.f; int Left = 0, Axle = 0; bool bFresh = true;
	base::Noise N; base::Low A, B; base::Ring R[4]; base::Phase P1, P2;
	Made Other;
	float Gust = 0.f, GustTo = 0.5f, Beat = 1.f, Syl[3] = {}, SylTo[3] = {};
};
} // namespace soundverse::sounds
