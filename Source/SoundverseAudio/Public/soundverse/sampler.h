// sampler.h      an instrument made of recordings: every note is taken from the recording made nearest to it, never the same
//                one twice running, and pulled to pitch. It is played with the same Press, Release, Bend and Pedal as the
//                instruments of voices.h. Nothing is allocated after it is made, so it can run on the sound thread.
#pragma once

#include "clip.h"
#include "voices.h"

#include <memory>
#include <vector>

namespace soundverse::play
{
/** One recording and the keys it is for. */
struct Zone
{
	std::shared_ptr<const base::Clip> Take;
	uint8_t Root = 60;                       // the note that was recorded
	uint8_t KeyLo = 0, KeyHi = 127;          // the notes it is used for
	uint8_t VelLo = 0, VelHi = 255;          // how hard they are struck
	float Gain = 1.f, Cents = 0.f;           // Cents: how far the recording is off its note
	int LoopFrom = -1, LoopTo = -1;          // frames that go round while the note is held; -1 = none
};

struct SampleSet
{
	std::vector<Zone> Zones;
	float Attack = 0.001f, Release = 0.18f;      // seconds
	bool bWhole = false;                         // drums and bells: a note rings to its end however short the key is held
};

/** Between four samples in a curve: a note pulled far from its root keeps its top end. bRound: behind the end comes the beginning. */
inline float Curve(const base::Clip& C, double Pos, int Side, bool bRound = false)
{
	const int I = static_cast<int>(std::floor(Pos)), N = C.Frames(), Ch = C.Channels == 2 ? Side : 0;
	const auto At = [&C, N, Ch, bRound](int J) { if (bRound) { J = J < 0 ? J + N : J >= N ? J - N : J; } return J < 0 || J >= N ? 0.f : static_cast<float>(C.Data[static_cast<size_t>(J) * C.Channels + Ch]); };
	const float F = static_cast<float>(Pos - I), A = At(I - 1), B = At(I), D = At(I + 1), E = At(I + 2);
	return (B + 0.5f * F * (D - A + F * (2.f * A - 5.f * B + 4.f * D - E + F * (3.f * (B - D) + E - A)))) * (1.f / 32768.f);
}

class Sampler
{
public:
	explicit Sampler(float InRate = 48000.f) : Rate(InRate) {}
	/** Whoever calls keeps the set alive for as long as this may sound. */
	void Use(const SampleSet* In) { AllOff(true); Set = In; }
	const SampleSet* Using() const { return Set; }

	void Press(int Key, float Midi, float Vel)
	{
		if (!Set) { return; }
		Vel = Finite(Vel, 0.f, 1.f); Midi = Finite(Midi, 0.f, 127.f);
		// Of all the recordings for this note, any but the last one used.
		const int K = static_cast<int>(std::lround(Midi)), Hard = static_cast<int>(std::lround(Vel * 255.f));
		int Fits = 0;
		for (const Zone& Z : Set->Zones) { Fits += For(Z, K, Hard) ? 1 : 0; }
		if (Fits == 0) { return; }
		int Pick = static_cast<int>(N.Unit() * 0.9999f * static_cast<float>(Fits));
		const Zone* Z = Nth(Pick, K, Hard);
		if (Z == Was && Fits > 1) { Z = Nth((Pick + 1) % Fits, K, Hard); }
		Was = Z;
		Note* Best = &V[0];
		for (Note& X : V) { if (X.bLive && X.bOn && X.Key == Key) { X.bOn = false; } }
		for (Note& X : V) { if (!X.bLive) { Best = &X; break; } if (X.Env * X.Gain < Best->Env * Best->Gain) { Best = &X; } }
		*Best = Note(); Best->bLive = Best->bOn = true; Best->Key = Key; Best->Z = Z;
		Best->Step = std::exp2((Midi - static_cast<float>(Z->Root) - Z->Cents * 0.01f) / 12.f) * Z->Take->Rate / Rate;
		Best->Gain = Z->Gain * (0.25f + 0.75f * Vel) * Vel;
	}
	void Release(int Key) { for (Note& X : V) { if (X.bLive && X.Key == Key) { X.bOn = false; } } }
	void Pedal(bool b) { bPedal = b; }
	void Bend(float Semis) { BendTo = Finite(Semis, -12.f, 12.f); }
	void AllOff(bool bNow = false) { bPedal = false; for (Note& X : V) { X.bOn = false; if (bNow) { X.bLive = false; } } }
	bool Silent() const { for (const Note& X : V) { if (X.bLive) { return false; } } return true; }

	/** Writes Count samples, one channel. */
	void Render(float* To, int Count)
	{
		std::memset(To, 0, sizeof(float) * static_cast<size_t>(std::max(0, Count)));
		if (!Set || Silent()) { return; }
		const float Up = 1.f / std::max(1.f, Set->Attack * Rate), Down = std::exp(-1.f / std::max(1.f, Set->Release * 0.3f * Rate)), Soft = 1.f - std::exp(-1.f / (0.012f * Rate));
		for (int I = 0; I < Count; ++I)
		{
			BendNow += (BendTo - BendNow) * Soft;
			const double Pull = BendNow == 0.f ? 1.0 : std::exp2(static_cast<double>(BendNow) / 12.0);
			for (Note& X : V)
			{
				if (!X.bLive) { continue; }
				const base::Clip& C = *X.Z->Take;
				const bool bHeld = X.bOn || bPedal || Set->bWhole;
				X.Env = bHeld ? std::min(1.f, X.Env + Up) : X.Env * Down;
				To[I] += (C.Channels == 2 ? 0.5f * (Curve(C, X.Pos, 0) + Curve(C, X.Pos, 1)) : Curve(C, X.Pos, 0)) * X.Env * X.Gain;
				X.Pos += X.Step * Pull;
				if (bHeld && X.Z->LoopFrom >= 0 && X.Z->LoopTo > X.Z->LoopFrom + 8 && X.Pos >= X.Z->LoopTo) { X.Pos -= X.Z->LoopTo - X.Z->LoopFrom; }
				if (X.Pos >= C.Frames() - 1 || (!bHeld && X.Env < 0.0002f)) { X.bLive = false; }
			}
		}
	}

private:
	struct Note { const Zone* Z = nullptr; double Pos = 0.0, Step = 1.0; float Env = 0.f, Gain = 0.f; int Key = 0; bool bLive = false, bOn = false; };
	static bool For(const Zone& Z, int K, int Hard) { return Z.Take && K >= Z.KeyLo && K <= Z.KeyHi && Hard >= Z.VelLo && Hard <= Z.VelHi; }
	const Zone* Nth(int I, int K, int Hard) const { for (const Zone& Z : Set->Zones) { if (For(Z, K, Hard) && I-- == 0) { return &Z; } } return nullptr; }
	float Rate; const SampleSet* Set = nullptr; const Zone* Was = nullptr;
	Note V[24]; Noise N; bool bPedal = false; float BendTo = 0.f, BendNow = 0.f;
};
} // namespace soundverse::play
