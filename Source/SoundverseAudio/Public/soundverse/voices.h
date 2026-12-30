// voices.h       the instruments of instruments.h, sounding. One Instrument is one player's: Choose, Press, Release, Bend,
//                Breath, Render. Nothing is allocated after it is made, so it can run on the sound thread. Plain C++.
#pragma once

#include "instruments.h"

namespace soundverse::play
{
// ------------------------------------------------------------------------------------------------ strokes on skins
enum class Hide : uint8_t { Plain, Loaded, Metal };      // an even skin, one with a black patch, no skin at all but a plate of bronze

struct Stroke
{
	const char* Name = ""; Hide H = Hide::Plain;
	float Hz = 200.f; bool bTuned = false;      // tuned: Hz is a multiple of the player's key note
	float Sec = 0.4f, Touch = 1.f, Where = 0.5f; // seconds it rings, milliseconds of touch, 0 = middle .. 1 = rim
	float Ground = 1.f;                         // how much of the lowest swing is left (a finger resting on the skin takes it away)
	float Slap = 0.f, SlapHz = 3000.f, SlapMs = 8.f;
	float From = 1.f, FromMs = 30.f;            // starts at this share of the pitch and slides to it
	 float Level = 1.f;
	int Also = -1; int Choke = 0;
};
constexpr int Pads = 10;

inline const Stroke TablaPads[Pads] = {
	{ .Name = "Na", .H = Hide::Loaded, .Hz = 1.f, .bTuned = true, .Sec = 0.75f, .Touch = 0.35f, .Where = 0.9f, .Ground = 0.12f, .Slap = 0.35f, .SlapHz = 3800.f, .SlapMs = 5.f, .Level = 1.f },
	{ .Name = "Tin", .H = Hide::Loaded, .Hz = 1.f, .bTuned = true, .Sec = 1.1f, .Touch = 0.6f, .Where = 0.62f, .Ground = 0.35f, .Slap = 0.12f, .SlapHz = 2600.f, .SlapMs = 5.f, .Level = 0.9f },
	{ .Name = "Tun", .H = Hide::Loaded, .Hz = 1.f, .bTuned = true, .Sec = 1.5f, .Touch = 1.1f, .Where = 0.2f, .Ground = 1.f, .Slap = 0.1f, .SlapHz = 1500.f, .SlapMs = 6.f, .Level = 1.f },
	{ .Name = "Te", .H = Hide::Loaded, .Hz = 1.f, .bTuned = true, .Sec = 0.055f, .Touch = 0.5f, .Where = 0.1f, .Ground = 0.8f, .Slap = 1.f, .SlapHz = 1500.f, .SlapMs = 11.f, .Level = 0.9f },
	{ .Name = "Re", .H = Hide::Loaded, .Hz = 1.f, .bTuned = true, .Sec = 0.05f, .Touch = 0.7f, .Where = 0.3f, .Ground = 0.8f, .Slap = 0.8f, .SlapHz = 1100.f, .SlapMs = 12.f, .Level = 0.8f },
	{ .Name = "Ge", .H = Hide::Loaded, .Hz = 88.f, .Sec = 1.0f, .Touch = 1.8f, .Where = 0.35f, .Slap = 0.15f, .SlapHz = 900.f, .SlapMs = 8.f, .From = 0.84f, .FromMs = 140.f, .Level = 1.5f },
	{ .Name = "Ghe, pressed", .H = Hide::Loaded, .Hz = 124.f, .Sec = 0.8f, .Touch = 1.8f, .Where = 0.35f, .Slap = 0.15f, .SlapHz = 900.f, .SlapMs = 8.f, .From = 0.62f, .FromMs = 210.f, .Level = 1.5f },
	{ .Name = "Ke", .H = Hide::Loaded, .Hz = 95.f, .Sec = 0.05f, .Touch = 1.f, .Where = 0.4f, .Slap = 1.2f, .SlapHz = 700.f, .SlapMs = 13.f, .Level = 1.f },
	{ .Name = "Dha", .H = Hide::Loaded, .Hz = 1.f, .bTuned = true, .Sec = 0.75f, .Touch = 0.35f, .Where = 0.9f, .Ground = 0.12f, .Slap = 0.35f, .SlapHz = 3800.f, .SlapMs = 5.f, .Level = 1.f, .Also = 5 },
	{ .Name = "Dhin", .H = Hide::Loaded, .Hz = 1.f, .bTuned = true, .Sec = 1.1f, .Touch = 0.6f, .Where = 0.62f, .Ground = 0.35f, .Slap = 0.12f, .SlapHz = 2600.f, .SlapMs = 5.f, .Level = 0.9f, .Also = 5 },
};

inline const Stroke KitPads[Pads] = {
	{ .Name = "Kick", .Hz = 50.f, .Sec = 0.42f, .Touch = 1.3f, .Where = 0.f, .Slap = 0.5f, .SlapHz = 2900.f, .SlapMs = 4.f, .From = 4.f, .FromMs = 20.f, .Level = 2.4f },
	{ .Name = "Snare", .Hz = 186.f, .Sec = 0.2f, .Touch = 0.5f, .Where = 0.45f, .Slap = 1.5f, .SlapHz = 3900.f, .SlapMs = 75.f, .From = 1.25f, .FromMs = 18.f, .Level = 1.2f },
	{ .Name = "Hat", .H = Hide::Metal, .Hz = 340.f, .Sec = 0.09f, .Touch = 0.12f, .Slap = 1.f, .SlapHz = 7600.f, .SlapMs = 24.f, .Level = 0.7f, .Choke = 1 },
	{ .Name = "Open hat", .H = Hide::Metal, .Hz = 340.f, .Sec = 0.9f, .Touch = 0.12f, .Slap = 0.85f, .SlapHz = 7600.f, .SlapMs = 190.f, .Level = 0.7f, .Choke = 1 },
	{ .Name = "Low tom", .Hz = 84.f, .Sec = 0.75f, .Touch = 1.1f, .Where = 0.28f, .Slap = 0.2f, .SlapHz = 1500.f, .SlapMs = 9.f, .From = 1.45f, .FromMs = 55.f, .Level = 1.7f },
	{ .Name = "Middle tom", .Hz = 122.f, .Sec = 0.62f, .Touch = 0.9f, .Where = 0.28f, .Slap = 0.2f, .SlapHz = 1900.f, .SlapMs = 8.f, .From = 1.4f, .FromMs = 48.f, .Level = 1.6f },
	{ .Name = "High tom", .Hz = 172.f, .Sec = 0.5f, .Touch = 0.8f, .Where = 0.28f, .Slap = 0.2f, .SlapHz = 2300.f, .SlapMs = 7.f, .From = 1.35f, .FromMs = 42.f, .Level = 1.5f },
	{ .Name = "Crash cymbal", .H = Hide::Metal, .Hz = 265.f, .Sec = 3.2f, .Touch = 0.3f, .Slap = 1.f, .SlapHz = 5200.f, .SlapMs = 480.f, .Level = 0.8f },
	{ .Name = "Ride cymbal", .H = Hide::Metal, .Hz = 410.f, .Sec = 2.6f, .Touch = 0.1f, .Slap = 0.3f, .SlapHz = 7000.f, .SlapMs = 260.f, .Level = 0.8f },
	{ .Name = "Rim", .Hz = 415.f, .Sec = 0.06f, .Touch = 0.25f, .Where = 0.75f, .Slap = 0.8f, .SlapHz = 2100.f, .SlapMs = 5.f, .Level = 1.6f },
};

inline const Stroke* PadsOf(What W) { return W == What::Drums ? KitPads : TablaPads; }

// ------------------------------------------------------------------------------------------------ what a voice needs from its player
struct Hand
{
	float Bend = 0.f;         // semitones
	float Breath = 0.8f;
	float Vibrato = 0.f;      // -1..1 now, in units of the instrument's own depth
	float Root = 60.f;        // the key note, for tuned drums
	float SlowOsc = 0.f;
	bool bPedal = false;

};

struct Swell { float V = 0.f; void Go(float To, float SecUp, float SecDown, float Count, float Rate) { V += (To - V) * (1.f - std::exp(-Count / ((To > V ? SecUp : SecDown) * Rate))); } };

inline float Curve(float X) { X = std::clamp(X, 0.f, 1.f); return 0.5f - 0.5f * std::cos(Pi * X); }

/** Stiff strings: every overtone a little sharp, because the high ones run through these allpasses faster. */
struct Sharp
{
	int M = 0; float A = 0.f, X1[4] = {}, Y1[4] = {};
	static float Lag(float A, float W) { return 1.f - 2.f / W * std::atan2(A * std::sin(W), 1.f + A * std::cos(W)); }
	void Set(float B, float Hz, int Count, float Rate)
	{
		M = 0; A = 0.f;
		if (B <= 0.f) { return; }
		const float W = Tau * Hz / Rate, T = Rate / Hz;
		const float N = std::clamp(3500.f / Hz, 2.f, 14.f), Wn = std::min(N * W, 2.6f), Nn = Wn / W;
		const float Want = T * (1.f - 1.f / std::sqrt((1.f + B * Nn * Nn) / (1.f + B)));
		if (Want < 0.02f) { return; }
		float Lo = -0.985f, Hi = 0.f;
		for (int i = 0; i < 22; ++i) { const float Mid = 0.5f * (Lo + Hi); if (float(Count) * (Lag(Mid, W) - Lag(Mid, Wn)) > Want || float(Count) * Lag(Mid, W) > 0.45f * T) { Lo = Mid; } else { Hi = Mid; } }
		A = Hi; M = Count;
	}
	float Delay(float Hz, float Rate) const { return M ? float(M) * Lag(A, Tau * Hz / Rate) : 0.f; }
	float Go(float X) { for (int i = 0; i < M; ++i) { const float Y = A * (X - Y1[i]) + X1[i]; X1[i] = X; Y1[i] = Y; X = Y; } return X; }
};

struct StringLoop
{
	Line L; Loss F; Sharp S; float D = 100.f, Y = 0.f;
	void Clear() { L.Clear(); F = Loss(); S = Sharp(); Y = 0.f; }
	float Want(float Hz, float Rate) const { return Rate / Hz - F.Delay(Hz, Rate) - S.Delay(Hz, Rate); }
	float Go(float In, float Buzz)
	{
		const float Short = Buzz > 0.f ? Buzz * D * std::clamp(Y, 0.f, 2.f) : 0.f;
		Y = In + S.Go(F.Go(L.Tap(D - Short)));
		L.Put(Y);
		return Y;
	}
};

struct Voice
{
	int Key = -1; bool bLive = false, bOn = false; float Midi = 60.f, MidiNow = 60.f, Vel = 0.8f; int Age = 0; uint32_t Born = 0;
	float Loud = 0.f, LastHz = 0.f; bool bWasOn = true;
	StringLoop S1, S2; Line C;
	Mode Modes[27]; float ModeGain[27] = {}, ModeRatio[27] = {}, ModeSec[27] = {}; int ModeCount = 0;
	Swell Air; Low Tone, NoiseTone, Shine; base::Ring Sweep; High Dc; Res Band, Roar;
	float P[9] = {}; float Q1 = 0.f, Q2 = 0.f, V1 = 0.f, V2 = 0.f; float Len = 100.f;
	float HamX = 0.f, HamV = 0.f, StrX = 0.f, HamF = 0.f; float HamK = 0.f, HamR = 0.f; bool bHam = false;
	float Follow = 0.f, NoiseEnv = 0.f; Stroke Pad;

	float Hz(const Row& R, const Hand& H, float VibCents) const
	{
		const float At = std::clamp((MidiNow - float(R.Lo)) / std::max(1.f, float(R.Hi - R.Lo)), 0.f, 1.f) * 4.f;
		const int I = std::min(3, int(At)); const float Off = R.Fix[I] + (R.Fix[I + 1] - R.Fix[I]) * (At - float(I));
		return std::clamp(HzOf(MidiNow + H.Bend + (H.Vibrato * VibCents - Off) * 0.01f), 16.f, 12000.f);
	}

	void Start(const Row& R, float InMidi, float InVel, bool bLegato, float Rate, const Hand& H)
	{
		Midi = InMidi; bOn = true;
		if (bLegato && bLive) { Vel = 0.5f * (Vel + InVel); return; }
		MidiNow = InMidi; Vel = InVel; Age = 0; bLive = true; Loud = 1.f; LastHz = 0.f; bWasOn = true;
		S1.Clear(); S2.Clear(); C.Clear(); Air = Swell(); Sweep = base::Ring(); Tone = Low(); NoiseTone = Low(); Shine = Low(); Dc = High(); Band = Res();
		Q1 = Q2 = V1 = V2 = 0.f; Follow = 0.f;
		const float F = Hz(R, H, 0.f); Len = Rate / F;
		for (int i = 0; i < 9; ++i) { P[i] = std::fmod(0.61803f * float(i + 1), 1.f); }
		if (R.M == Model::Hammer)
		{
			// A felt or wooden hammer: the faster it comes, the harder the felt gets and the shorter it stays.
			const float High01 = std::clamp((InMidi - 21.f) / 87.f, 0.f, 1.f);
			const float Ms = R.Edge * (1.55f - 1.15f * High01), Rise = Ms / 3.f;
			HamV = 0.1f + 0.9f * std::pow(InVel, 1.5f); HamX = StrX = HamF = 0.f; bHam = true;
			HamK = 1.75f / std::pow(Rise, 3.5f); HamR = 0.07f * Ms;
		}

	}

	void StartPad(const Stroke& K, float InVel, float Rate, const Hand& H)
	{
		// How each shape of a round skin is numbered: circles around, circles in; its pitch over the lowest; the zero of its Bessel function.
		struct Shape { int M; float Z, Plain, Loaded; };
		static constexpr Shape All[] = { { 0, 2.405f, 1.f, 1.f }, { 1, 3.832f, 1.594f, 2.f }, { 2, 5.136f, 2.136f, 3.f }, { 0, 5.520f, 2.296f, 3.01f }, { 3, 6.380f, 2.653f, 4.f }, { 1, 7.016f, 2.918f, 4.02f },
			{ 4, 7.588f, 3.156f, 5.02f }, { 2, 8.417f, 3.500f, 5.05f }, { 0, 8.654f, 3.600f, 5.08f }, { 5, 8.771f, 3.652f, 6.1f }, { 3, 9.761f, 4.060f, 6.3f }, { 1, 10.173f, 4.231f, 6.7f } };
		Pad = K; Vel = InVel; Age = 0; bLive = true; bOn = false; Loud = 1.f; ModeCount = 0; Follow = 0.f; NoiseEnv = 1.f; Q1 = 0.f;
		Midi = MidiNow = 60.f; Dc = High(); Dc.Set(1400.f, Rate); Band = Res(); Band.Set(K.SlapHz, 1.1f, Rate); Tone = Low(); Tone.Set(9000.f, Rate);
		if (K.bTuned) { Pad.Hz = K.Hz * HzOf(H.Root + (H.Root > 66.f ? -12.f : 0.f)); }
		if (K.H == Hide::Plain || K.H == Hide::Loaded)
		{
			for (const Shape& S : All)
			{
				const float Ratio = K.H == Hide::Plain ? S.Plain : S.Loaded;
				ModeRatio[ModeCount] = Ratio;
				ModeSec[ModeCount] = K.Sec * std::pow(Ratio, -0.75f);
				ModeGain[ModeCount] = Bessel(S.M, S.Z * 0.96f * K.Where) * (ModeCount == 0 ? K.Ground : 1.f) * (S.M ? 1.3f : 1.f);
				Modes[ModeCount++] = Mode();
			}
		}
		else
		{
			// Bronze: its swings lie close together and fit no scale, and every stroke wakes them a little differently.
			for (int I = 0; I < 27; ++I)
			{
				const float Odd = std::fmod(0.61803f * float(I + 1), 1.f), New = std::fmod(0.7548f * float(I + 1) + 0.37f * Vel, 1.f);
				ModeRatio[I] = std::exp2(5.05f * (float(I) + 0.9f * Odd) / 27.f); ModeSec[I] = K.Sec * std::pow(ModeRatio[I], -0.3f) * (0.7f + 0.6f * Odd); ModeGain[I] = (0.1f + 0.16f * New) * std::min(1.f, 0.35f + 0.05f * float(I)); Modes[I] = Mode();
			}
			ModeCount = 27;
		}

	}

	/** Adds Count samples (at most Step). */
	void Add(float* Out, int Count, const Row& R, const Hand& H, float Rate, Noise& N)
	{
		if (!bLive) { return; }
		float Peak = 0.f;
		MidiNow += (Midi - MidiNow) * (1.f - std::exp(-float(Count) / (0.022f * Rate)));
		if (std::fabs(Midi - MidiNow) < 0.002f) { MidiNow = Midi; }
		float Buf[Step] = {};
		const bool bHeld = bOn || H.bPedal;
		switch (R.M)
		{
		case Model::Pluck: case Model::Hammer: Strings(Buf, Count, R, H, bHeld, Rate, N); break;
		case Model::Bow: Bow(Buf, Count, R, H, Rate, N); break;
		case Model::Flute: Jet(Buf, Count, R, H, Rate, N); break;
		case Model::Skin: Skin(Buf, Count, Rate, N); break;
		case Model::Reed: Reed(Buf, Count, R, H, Rate, N); break;
		case Model::Synth: Circuit(Buf, Count, R, H, bHeld, Rate); break;
		}
		for (int i = 0; i < Count; ++i) { Peak = std::max(Peak, std::fabs(Buf[i])); }
		if (!std::isfinite(Peak) || Peak > 50.f) { bLive = false; return; }      // never let one bad voice out
		for (int i = 0; i < Count; ++i) { Out[i] += Buf[i]; }
		Loud = std::max(Peak, Loud * std::exp(-float(Count) / (0.03f * Rate)));
		Age += Count;
		const bool bSpeaks = R.M == Model::Bow || R.M == Model::Flute || R.M == Model::Reed || R.M == Model::Synth;
		if (Loud < 0.00005f && Age > int(0.05f * Rate) && !(bSpeaks && bOn)) { bLive = false; }
	}

private:
	void Strings(float* Out, int Count, const Row& R, const Hand& H, bool bHeld, float Rate, Noise& N)
	{
		const bool bHammer = R.M == Model::Hammer;
		const float F = Hz(R, H, 14.f);
		if (std::fabs(F - LastHz) > 0.0005f * F || bHeld != bWasOn)
		{
			const bool bFirst = LastHz <= 0.f;
			LastHz = F; bWasOn = bHeld;
			const bool bStop = !bHeld && R.Stop > 0.f && !(bHammer && Midi > 89.f);      // a piano has no dampers up there
			const float Palm = Vel < 0.f ? 0.05f + 0.1f * Vel : 1.f;      // the palm on the bridge
			const float T0 = bStop ? R.Stop : R.T0 * std::pow(220.f / F, 0.55f) * (Palm < 1.f ? 0.35f * Palm : 1.f), T1 = std::min(T0, bStop ? 0.6f * R.Stop : R.T1 * std::pow(220.f / F, 0.12f) * Palm);
			const float F1 = F * std::pow(2.f, -0.4f * R.Twin / 1200.f), F2 = F * std::pow(2.f, 0.6f * R.Twin / 1200.f);
			S1.F.Set(F1, T0, T1, 5000.f, Rate); S2.F.Set(F2, bHammer && !bStop ? 2.3f * T0 : T0 * 0.9f, T1, 5000.f, Rate);
			if (bFirst || std::fabs(H.Bend) < 0.01f) { S1.S.Set(R.Stiff, F1, bHammer ? 4 : 1, Rate); S2.S.Set(R.Stiff, F2, bHammer ? 4 : 1, Rate); }
			Q1 = S1.Want(F1, Rate); Q2 = S2.Want(F2, Rate);
			if (bFirst) { S1.D = Q1; S2.D = Q2; }
		}
		const float G1 = (Q1 - S1.D) / float(Count), G2 = (Q2 - S2.D) / float(Count);
		const float Vv = 0.12f + 0.88f * Vel * Vel, At = R.At * Len;
		const float Edge = std::clamp((R.Edge * (1.9f - 1.2f * Vel) + 0.45f * (1.f - Vel) * (1.f - Vel)) * 0.001f * Rate, 2.f, 1.4f * At + 2.f);
		const bool bTwin = R.Twin > 0.f; const float Dt = 1000.f / Rate;
		const float Fade = std::exp(-1.f / (0.0016f * Rate));
		for (int i = 0; i < Count; ++i)
		{
			const float T = float(Age + i); float X = 0.f;
			S1.D += G1; S2.D += G2;
			if (bHammer)
			{
				float Now = 0.f;
				if (bHam)
				{
					const float Back = C.Tap(std::max(2.f, At));
					StrX += (HamF - Back) * HamR * Dt; HamX += HamV * Dt;
					const float Press = std::max(0.f, HamX - StrX);
					HamF = HamK * Press * Press * std::sqrt(Press); HamV -= HamF * Dt; Now = HamF;
					if ((Press <= 0.f && T > 8.f) || T > 0.02f * Rate) { bHam = false; HamF = 0.f; Now = 0.f; }
				}
				if (T < 0.03f * Rate + At) { X = (Now - C.Tap(std::max(2.f, At))) * 0.55f; C.Put(Now); }
				NoiseEnv = T < 1.f ? 1.f : NoiseEnv * std::exp(-1.f / (0.011f * Rate));
				Out[i] += NoiseTone.Go(N.Next()) * NoiseEnv * R.Air * 0.5f * Vv; NoiseTone.K = 0.12f;
			}
			else if (T < Len + Edge)
			{
				// The string is pulled aside at one place and let go: what reaches the bridge is one flat step a period, as long as the plucking point is far from it.
				const float Up = Curve(T / Edge);
				X = Up - Curve((T - At) / Edge) - R.At * (Up - Curve((T - Len) / Edge));
				NoiseEnv = T < 1.f ? 1.f : NoiseEnv * Fade;
				X = (X + N.Next() * R.Air * NoiseEnv * 0.45f) * Vv;
			}
			const float A = S1.Go(X, 0.f), B = bTwin ? S2.Go(X, 0.f) : 0.f;
			float Y = bTwin ? (bHammer ? 0.72f * A + 0.28f * B : 0.58f * A + 0.42f * B) : A;
			if (R.Pick > 0.f) { C.Put(Y); Y -= C.Tap(std::max(2.f, R.Pick * Len)); }      // the pickup hears one place of the string: the wave going by, and the same wave coming back
			Out[i] += Y;
		}
	}

	void Bow(float* Out, int Count, const Row& R, const Hand& H, float Rate, Noise& N)
	{
		const float Before = Air.V; Air.Go(bOn ? 1.f : 0.f, 0.035f, R.Stop * 0.3f, float(Count), Rate);
		const float F = Hz(R, H, 17.f), Pole = std::exp(-Tau * R.Tone / Rate);
		const float Lag = std::atan2(Pole * std::sin(Tau * F / Rate), 1.f - Pole * std::cos(Tau * F / Rate)) / (Tau * F / Rate);
		const float Total = std::max(8.f, Rate / F - Lag), Want1 = Total * (1.f - R.At), Want2 = std::max(2.f, Total * R.At);
		if (LastHz <= 0.f) { Q1 = Want1; Q2 = Want2; LastHz = F; Tone.K = 1.f - Pole; }
		const float G1 = (Want1 - Q1) / float(Count), G2 = (Want2 - Q2) / float(Count);
		const float Strong = std::clamp(0.35f + 0.65f * Vel, 0.f, 1.f) * (0.3f + 0.7f * H.Breath);
		// The hair must press harder as the bow moves faster, or the string slips twice a turn and jumps up an octave.
		const float Slope = 3.1f - 2.2f * Strong; Shine.Set(1200.f + 9000.f * Strong * Strong, Rate);
		for (int i = 0; i < Count; ++i)
		{
			Q1 += G1; Q2 += G2;
			const float E = Before + (Air.V - Before) * float(i) / float(Count);
			const float Speed = E * (0.04f + 0.185f * Strong) * (1.f + R.Air * N.Next());
			const float Bridge = -0.955f * Tone.Go(S2.L.Tap(Q2)), Nut = -S1.L.Tap(Q1);
			const float Slip = Speed - (Bridge + Nut);
			float Grip = std::fabs((Slip + 0.0015f) * Slope) + 0.75f; Grip *= Grip; Grip = std::clamp(1.f / (Grip * Grip), 0.01f, 0.98f);
			const float Push = Slip * Grip * std::min(1.f, E * 3.f);
			S1.L.Put(Bridge + Push); S2.L.Put(Nut + Push);
			Out[i] += 3.2f * Shine.Go(Bridge) * (0.12f + 0.88f * Strong);
		}
	}

	void Jet(float* Out, int Count, const Row& R, const Hand& H, float Rate, Noise& N)
	{
		const float Before = Air.V; Air.Go(bOn ? 1.f : 0.f, 0.028f, R.Stop * 0.3f, float(Count), Rate);
		const float F = Hz(R, H, 13.f), Fl = F / 1.5f, Pole = std::exp(-Tau * R.Tone / Rate);
		const float Lag = std::atan2(Pole * std::sin(Tau * F / Rate), 1.f - Pole * std::cos(Tau * F / Rate)) / (Tau * F / Rate);
		const float Want = std::max(6.f, Rate / Fl - Lag);
		if (LastHz <= 0.f) { Q1 = Want; LastHz = F; Tone.K = 1.f - Pole; Dc.Set(25.f, Rate); NoiseTone.Set(5500.f, Rate); }
		const float G1 = (Want - Q1) / float(Count);
		const float Blow = 1.02f + 0.24f * (0.4f * Vel + 0.6f * H.Breath) + 0.03f * H.Vibrato;
		const float Strong = 0.4f * Vel + 0.6f * H.Breath; Shine.Set(700.f + 6500.f * Strong * Strong, Rate);
		const float Fuzz = R.Air * (0.7f + 1.6f * std::exp(-float(Age) / (0.05f * Rate)));
		for (int i = 0; i < Count; ++i)
		{
			Q1 += G1;
			const float E = Before + (Air.V - Before) * float(i) / float(Count), Hiss = NoiseTone.Go(N.Next());
			const float Breath = E * Blow * (1.f + Fuzz * Hiss);
			const float Back = Dc.Go(-Tone.Go(S1.L.Tap(Q1)));
			C.Put(Breath - 0.5f * Back);
			const float J = C.Tap(std::max(2.f, Q1 * 0.32f));
			S1.L.Put(std::clamp(J * (J * J - 1.f), -1.f, 1.f) + 0.5f * Back);
			Out[i] += (0.55f * Shine.Go(S1.L.Tap(2.f)) + 0.10f * R.Air * Hiss * E) * (0.2f + 0.8f * Strong);
		}
	}

	/** A cone of air with a reed at its narrow end: the reed shuts when the pressure in the mouth wins, and the wave coming back opens it again. */
	void Reed(float* Out, int Count, const Row& R, const Hand& H, float Rate, Noise& N)
	{
		// The reed opens and slams shut once a turn: the harder you blow, the harder it slams. It can't jump to its overtone, as a bore of delays does.
		const float Before = Air.V; Air.Go(bOn ? 1.f : 0.f, 0.016f, R.Stop * 0.3f, float(Count), Rate);
		const float Sec = float(Age) / Rate, F = Hz(R, H, 15.f) * (1.f - 0.02f * std::exp(-Sec / 0.03f)), Turn = F / Rate;      // it comes up to the note from just below
		const float Strong = 0.45f * Vel + 0.55f * H.Breath, Slam = 1.6f + 4.2f * Strong, Fuzz = R.Air * (1.f + 3.f * std::exp(-Sec / 0.03f));
		if (LastHz <= 0.f) { LastHz = F; NoiseTone.Set(5200.f, Rate); Dc.Set(30.f, Rate); V1 = 1.f; }
		Tone.Set(R.Tone, Rate); Shine.Set(1500.f + 2.f * F + 8000.f * Strong * Strong, Rate);
		for (int i = 0; i < Count; ++i)
		{
			P[0] += Turn; if (P[0] >= 1.f) { P[0] -= 1.f; V1 = 1.f + 0.05f * N.Next(); }
			const float E = Before + (Air.V - Before) * float(i) / float(Count), Hiss = NoiseTone.Go(N.Next()), Open = std::sin(Tau * P[0]);
			const float X = V1 * (0.75f * base::Saw(P[0], Turn) + 0.4f * std::tanh(Slam * (Open + 0.6f * std::sin(2.f * Tau * P[0] + 0.6f) - 0.45f))) + Fuzz * Hiss * (0.6f + 0.4f * Open);
			Out[i] += Tone.Go(Shine.Go(Dc.Go(X))) * E * (0.22f + 0.78f * Strong);
		}
	}
	/** Two saws a hair apart and a square an octave below, through a filter that opens with every stroke. */
	void Circuit(float* Out, int Count, const Row& R, const Hand& H, bool bHeld, float Rate)
	{
		const float Before = Air.V; Air.Go(bHeld ? 1.f : 0.f, 0.004f, R.Stop * 0.3f, float(Count), Rate);
		const float F = Hz(R, H, 10.f), Up = std::exp2(R.Twin / 2400.f), Turn1 = F * Up / Rate, Turn2 = F / Up / Rate, Turn3 = 0.5f * F / Rate, Sec = float(Age) / Rate;
		const float Strong = 0.5f * Vel + 0.5f * H.Breath;
		Sweep.Set(std::max(1.5f * F, 350.f + 2.f * F) + (900.f + 5200.f * Strong * Strong) * (0.3f + 0.7f * std::exp(-Sec / 0.35f)), 1.3f, Rate);
		for (int i = 0; i < Count; ++i)
		{
			for (int k = 0; k < 3; ++k) { P[k] += k == 0 ? Turn1 : k == 1 ? Turn2 : Turn3; if (P[k] >= 1.f) { P[k] -= 1.f; } }
			const float Half = P[2] >= 0.5f ? P[2] - 0.5f : P[2] + 0.5f, Below = 0.5f * (base::Saw(P[2], Turn3) - base::Saw(Half, Turn3));
			Sweep.Go(0.5f * base::Saw(P[0], Turn1) + 0.5f * base::Saw(P[1], Turn2) + 0.15f * Below);
			Out[i] += Sweep.B * (Before + (Air.V - Before) * float(i) / float(Count)) * (0.3f + 0.7f * Vel);
		}
	}

	void Skin(float* Out, int Count, float Rate, Noise& N)
	{
		const float Tc = std::max(3.f, Pad.Touch * (1.6f - 0.8f * Vel) * 0.001f * Rate), Strong = 0.08f + 0.92f * Vel * Vel;
		const float Slide = 1.f + (Pad.From - 1.f) * std::exp(-float(Age) / (Pad.FromMs * 0.001f * Rate));
		for (int m = 0; m < ModeCount; ++m) { Modes[m].Set(Pad.Hz * ModeRatio[m] * Slide, ModeSec[m] * (bWasOn ? 1.f : 0.04f), Rate); }
		const float Fade = std::exp(-1.f / (Pad.SlapMs * 0.001f * Rate * (bWasOn ? 1.f : 0.05f)));
		for (int i = 0; i < Count; ++i)
		{
			const float T = float(Age + i), Hit = T < Tc ? (1.f - std::cos(Tau * T / Tc)) / Tc * Strong : 0.f;
			float X = 0.f; for (int m = 0; m < ModeCount; ++m) { X += Modes[m].Go(Hit * ModeGain[m]); }
			const float Fuzz = N.Next();
			float Y = X + Band.Go(Fuzz) * Pad.Slap * NoiseEnv * std::min(1.f, T / 12.f) * Strong * (0.5f + 0.5f * Vel) * 0.9f;
			NoiseEnv *= Fade;

			Out[i] += Y * Pad.Level;
		}
	}
};

// ------------------------------------------------------------------------------------------------ one player's instrument
class Instrument
{
public:
	explicit Instrument(float InRate = 48000.f) : Rate(InRate) { Choose(What::Guitar); }

	void Choose(What W)
	{
 Kind = What(std::clamp(int(W), 0, WhatCount - 1)); R = &RowOf(Kind); AllOff(true);
      // the other machine has other sounds under the same numbers
		H = Hand(); H.Root = Root; BendTo = 0.f; BreathTo = H.Breath;
		Air.Set(R->BoxMs, R->BoxSec, 5200.f, Rate);
		for (int i = 0; i < 8; ++i) { Body[i] = Res(); if (R->Body[i].G > 0.f) { Body[i].Set(R->Body[i].Hz, R->Body[i].Q, Rate); } }
		Out = High(); Out.Set(R->M == Model::Skin || Kind == What::Bass ? 24.f : 38.f, Rate);
		Speaker = base::Low2(); Speaker.Set(R->Speaker, Rate);

	}
	What Playing() const { return Kind; }
	const Row& Info() const { return *R; }

	/** The key note of the player: the tuned drum follows it. */
	void SetKey(int InRoot, const int* = nullptr, int = 0) { Root = float(60 + ((InRoot % 12) + 12) % 12); H.Root = Root; }

	void Press(int Key, float Midi, float Vel)
	{
		Vel = Finite(Vel, 0.05f, 1.f); Midi = Finite(Midi, 0.f, 127.f);
		if (R->M == Model::Skin) { Strike(int(Midi), Vel); return; }
		while (Midi < float(R->Lo)) { Midi += 12.f; }
		while (Midi > float(R->Hi)) { Midi -= 12.f; }
		const bool bMono = R->Poly == 1;
		if (bMono)
		{
			if (HeldCount < 8) { Held[HeldCount++] = { Key, Midi }; }
			V[0].Key = Key; V[0].Start(*R, Midi, Vel, V[0].bLive && V[0].bOn, Rate, H); V[0].Born = ++Clock;
			return;
		}
		Voice* Best = nullptr;
		for (int i = 0; i < R->Poly && i < MostVoices; ++i) { if (V[i].bLive && V[i].Key == Key && V[i].bOn) { V[i].bOn = false; } }
		for (int i = 0; i < R->Poly && i < MostVoices; ++i) { if (!V[i].bLive) { Best = &V[i]; break; } }
		if (!Best)
		{
			Best = &V[0];
			for (int i = 1; i < R->Poly && i < MostVoices; ++i) { const float A = V[i].Loud * (V[i].bOn ? 4.f : 1.f), B = Best->Loud * (Best->bOn ? 4.f : 1.f); if (A < B) { Best = &V[i]; } }
			Steal(*Best);
		}
		Best->Key = Key; Best->Start(*R, Midi, Vel, false, Rate, H); Best->Born = ++Clock;
	}
	void Release(int Key)
	{
		const bool bMono = R->Poly == 1;
		if (bMono)
		{
			int To = 0; for (int i = 0; i < HeldCount; ++i) { if (Held[i].Key != Key) { Held[To++] = Held[i]; } } HeldCount = To;
			if (HeldCount > 0) { V[0].Key = Held[HeldCount - 1].Key; V[0].Midi = Held[HeldCount - 1].Midi; } else if (V[0].Key == Key) { V[0].bOn = false; }
			return;
		}
		for (Voice& X : V) { if (X.bLive && X.Key == Key) { X.bOn = false; } }
	}
	void Strike(int Pad, float Vel)
	{
		if (R->M != Model::Skin || Pad < 0) { return; }
		const Stroke* All = PadsOf(Kind); int Now = Pad % Pads;
		for (int n = 0; n < 2 && Now >= 0; ++n)
		{
			const Stroke& K = All[Now];
			if (K.Choke) { for (Voice& X : V) { if (X.bLive && X.Pad.Choke == K.Choke) { X.bWasOn = false; } } }
			Voice* Best = &V[0]; for (Voice& X : V) { if (!X.bLive) { Best = &X; break; } if (X.Loud < Best->Loud) { Best = &X; } }
			if (Best->bLive) { Steal(*Best); }
			Best->Key = Now; Best->bWasOn = true; Best->StartPad(K, Finite(Vel, 0.05f, 1.f), Rate, H); Best->Born = ++Clock;
			Now = K.Also;
		}
	}
	void Pedal(bool b) { H.bPedal = b; }
	void Bend(float Semis) { BendTo = Finite(Semis, -12.f, 12.f); }
	void Breath(float B) { BreathTo = Finite(B, 0.f, 1.f); }
	void Vibrato(float Depth) { VibDepth = Finite(Depth, 0.f, 2.f); }
	void AllOff(bool bNow = false) { HeldCount = 0; H.bPedal = false; for (Voice& X : V) { X.bOn = false; if (bNow) { X.bLive = false; } } }
	bool Silent() const { for (const Voice& X : V) { if (X.bLive) { return false; } } return Tail < 0.00003f; }
	int Sounding() const { int N1 = 0; for (const Voice& X : V) { N1 += X.bLive ? 1 : 0; } return N1; }

	/** Writes Count samples, one channel, about -1..1. */
	void Render(float* To, int Count)
	{
		if (Silent()) { std::memset(To, 0, sizeof(float) * size_t(std::max(0, Count))); return; }
		while (Count > 0)
		{
			const int N1 = std::min(Count, Step); float Mix[Step] = {};
			const float K = float(N1) / Rate;
			H.Bend += (BendTo - H.Bend) * (1.f - std::exp(-K / 0.012f));
			H.Breath += (BreathTo - H.Breath) * (1.f - std::exp(-K / 0.03f));
			// Nobody shakes a note from its first instant: the vibrato comes in when it is held.
			const float Settled = std::clamp((float(V[0].Age) / Rate - 0.28f) * 3.f, 0.f, 1.f);
			VibP += K * (5.4f + 0.3f * std::sin(Tau * SlowP)); VibP -= std::floor(VibP); SlowP += K * 0.31f; SlowP -= std::floor(SlowP);
			H.Vibrato = std::sin(Tau * VibP) * (R->Poly == 1 ? (0.25f + 0.75f * VibDepth) * Settled : VibDepth);

			for (Voice& X : V) { X.Add(Mix, N1, *R, H, Rate, N); }
			float Top = 0.f;
			for (int i = 0; i < N1; ++i)
			{
				float X = Mix[i] + Ghost * GhostV; Ghost *= 0.985f;
				float Y = X * R->Dry;
				for (int b = 0; b < 8; ++b) { if (R->Body[b].G > 0.f) { Y += R->Body[b].G * Body[b].Go(X); } }
				if (R->Box > 0.f) { Y += R->Box * Air.Go(X); }
				if (R->Drive > 0.f) { const float A = R->Drive * Y; Y = Speaker.Go(std::tanh(A + 0.15f) - 0.14888503f); }      // valves lean on one side a little more than on the other
				Y = Out.Go(Y) * R->Level;
				// Loud passages lean on the ceiling instead of hitting it.
				const float Abs = std::fabs(Y); if (Abs > 0.7f) { Y = std::copysign(0.7f + 0.3f * std::tanh((Abs - 0.7f) / 0.3f), Y); }
				if (!std::isfinite(Y)) { Y = 0.f; Choose(Kind); }
				To[i] = Y; Top = std::max(Top, std::fabs(Y));
			}
			Tail = std::max(Top, Tail * std::exp(-K / 0.05f));
			To += N1; Count -= N1;
		}
	}
	float Rate;

private:
	struct HeldKey { int Key; float Midi; };
	void Steal(Voice& X) { X.bLive = false; }

	What Kind = What::Guitar; const Row* R = &Rows[0]; Hand H;
	Voice V[MostVoices]; HeldKey Held[8] = {}; int HeldCount = 0; uint32_t Clock = 0;

 float Root = 60.f;
	Wood Air; Res Body[8]; High Out; base::Low2 Speaker;
	float BendTo = 0.f, BreathTo = 0.8f, VibDepth = 0.5f, VibP = 0.f, SlowP = 0.f, Tail = 0.f, Ghost = 0.f, GhostV = 0.f;
	Noise N;
};
}
