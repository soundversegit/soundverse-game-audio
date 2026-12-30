// instruments.h  ten instruments a player can play. Nothing is recorded: each one is worked out the way the real one makes its
//                sound. A string is a wave running up and down between bridge and finger; a hammer is felt pressed into it; a
//                bow grabs and slips; a bansuri is a jet of air tipping over an edge; a tabla is a skin whose black patch pulls
//                its overtones into tune; a pickup hears one place of a steel string and the amplifier leans on it; a cymbal is
//                a crowd of swings that fit nowhere; a saxophone's reed opens and shuts on a cone of air. So a hard stroke is
//                brighter and not only louder, and no two notes are the same.
#pragma once

#include "base.h"

#include <cstring>

namespace soundverse::play
{
using base::Finite;
using base::Low;
using base::Noise;
using base::Tau;
constexpr float Pi = 3.14159265359f;
constexpr int MostVoices = 12;
constexpr int Step = 32;      // pitch, breath and vibrato move once per this many samples, in a straight line within it

inline float HzOf(float Midi) { return 440.f * std::pow(2.f, (Midi - 69.f) / 12.f); }

// ------------------------------------------------------------------------------------------------ pieces
struct Line
{
	static constexpr int Size = 4096;
	float B[Size] = {}; int W = 0;
	void Clear() { std::memset(B, 0, sizeof(B)); W = 0; }
	void Put(float X) { B[W] = X; W = (W + 1) & (Size - 1); }
	/** What went in D samples ago (1 = the last one), between the samples too. */
	float Tap(float D) const
	{
		D = std::clamp(D, 2.f, float(Size - 4));
		const int I = int(D); const float F = D - float(I);
		const float A = B[(W - I + 1) & (Size - 1)], C = B[(W - I) & (Size - 1)], E = B[(W - I - 1) & (Size - 1)], G = B[(W - I - 2) & (Size - 1)];
		return -F * (F - 1.f) * (F - 2.f) / 6.f * A + (F + 1.f) * (F - 1.f) * (F - 2.f) * 0.5f * C - (F + 1.f) * F * (F - 2.f) * 0.5f * E + (F + 1.f) * F * (F - 1.f) / 6.f * G;
	}
};

/** What a string loses on each trip: a little at the bottom, much more at the top. */
struct Loss
{
	float G = 1.f, P = 0.f, Y = 0.f;
	static float Gain(float P, float W) { return (1.f - P) / std::sqrt(1.f + P * P - 2.f * P * std::cos(W)); }
	/** T0 = seconds until the note is silent, T1 = the same at Hi hertz. */
	void Set(float Hz, float T0, float T1, float Hi, float Rate)
	{
		Hi = std::min(std::max(Hi, 3.f * Hz), 0.42f * Rate);
		const float W0 = Tau * Hz / Rate, W1 = Tau * Hi / Rate;
		const float Want = std::pow(10.f, -3.f / Hz * std::max(0.f, 1.f / T1 - 1.f / T0));
		float A = 0.f, B = 0.995f;
		for (int i = 0; i < 18; ++i) { const float M = 0.5f * (A + B); if (Gain(M, W1) / Gain(M, W0) > Want) { A = M; } else { B = M; } }
		P = 0.5f * (A + B);
		G = std::min(std::pow(10.f, -3.f / (Hz * T0)) / Gain(P, W0), 0.99995f);
	}
	float Delay(float Hz, float Rate) const { const float W = Tau * Hz / Rate; return std::atan2(P * std::sin(W), 1.f - P * std::cos(W)) / W; }
	float Go(float X) { Y = G * (1.f - P) * X + P * Y; return Y; }
};

struct Res
{
	float B0 = 0.f, A1 = 0.f, A2 = 0.f, X1 = 0.f, X2 = 0.f, Y1 = 0.f, Y2 = 0.f;
	void Set(float Hz, float Q, float Rate)
	{
		const float W = Tau * std::min(Hz, 0.45f * Rate) / Rate, A = std::sin(W) / (2.f * Q), N = 1.f / (1.f + A);
		B0 = A * N; A1 = -2.f * std::cos(W) * N; A2 = (1.f - A) * N;
	}
	float Go(float X) { const float Y = B0 * (X - X2) - A1 * Y1 - A2 * Y2; X2 = X1; X1 = X; Y2 = Y1; Y1 = Y; return Y; }
};

struct High { float X1 = 0.f, Y = 0.f, K = 0.995f; void Set(float Hz, float Rate) { K = std::exp(-Tau * Hz / Rate); } float Go(float X) { Y = K * (Y + X - X1); X1 = X; return Y; } };

/** One way a bar, bell or skin can swing. Its pitch can be moved while it rings. */
struct Mode
{
	float C = 1.f, S = 0.f, R = 0.f, X = 0.f, Y = 0.f;
	void Set(float Hz, float T60, float Rate) { const float W = Tau * std::min(Hz, 0.45f * Rate) / Rate; C = std::cos(W); S = std::sin(W); R = Hz < 0.45f * Rate ? std::pow(10.f, -3.f / (std::max(T60, 0.002f) * Rate)) : 0.f; }
	float Go(float In) { const float Nx = R * (X * C - Y * S) + In, Ny = R * (X * S + Y * C); X = Nx; Y = Ny; return Y; }
};

/** Bessel function, for how much each shape of a round skin moves at a distance from the middle. */
inline float Bessel(int M, float X)
{
	float Term = 1.f; for (int i = 1; i <= M; ++i) { Term *= 0.5f * X / float(i); }
	float Sum = Term; for (int k = 1; k < 24; ++k) { Term *= -0.25f * X * X / float(k * (k + M)); Sum += Term; }
	return Sum;
}

/** Wood and air: many small echoes in a closed box, over in a fraction of a second. */
struct Wood
{
	Line L[4]; Low F[4]; float D[4] = {}, G[4] = {};
	void Set(float Size, float Sec, float Bright, float Rate)
	{
		const float Ms[4] = { 5.3f, 7.9f, 11.3f, 14.9f };
		for (int i = 0; i < 4; ++i) { D[i] = Ms[i] * Size * 0.001f * Rate; G[i] = std::pow(10.f, -3.f * D[i] / (Sec * Rate)); F[i].Set(Bright, Rate); L[i].Clear(); }
	}
	float Go(float X)
	{
		float V[4], Sum = 0.f;
		for (int i = 0; i < 4; ++i) { V[i] = F[i].Go(L[i].Tap(D[i])) * G[i]; Sum += V[i]; }
		for (int i = 0; i < 4; ++i) { L[i].Put(X * (i & 1 ? -1.f : 1.f) + V[i] - 0.5f * Sum); }
		return 0.5f * (V[0] + V[1] - V[2] + V[3]);
	}
};

struct Room
{
	Line L[8]; Low F[8]; float D[8] = {}, G[8] = {};
	void Set(float Size, float Sec, float Rate)
	{
		const float Ms[8] = { 23.1f, 29.7f, 33.3f, 37.9f, 41.7f, 47.3f, 53.9f, 59.3f };
		for (int i = 0; i < 8; ++i) { D[i] = std::min(Ms[i] * Size * 0.001f * Rate, 4000.f); G[i] = std::pow(10.f, -3.f * D[i] / (Sec * Rate)); F[i].Set(5200.f, Rate); L[i].Clear(); }
	}
	void Go(float X, float& Left, float& Right)
	{
		float V[8], Sum = 0.f;
		for (int i = 0; i < 8; ++i) { V[i] = F[i].Go(L[i].Tap(D[i])) * G[i]; Sum += V[i]; }
		for (int i = 0; i < 8; ++i) { L[i].Put(X * (i & 1 ? -0.7f : 0.7f) + V[i] - 0.25f * Sum); }
		Left = V[0] - V[2] + V[4] - V[6]; Right = V[1] - V[3] + V[5] - V[7];
	}
};

// ------------------------------------------------------------------------------------------------ what there is to play
enum class Model : uint8_t { Pluck, Hammer, Bow, Flute, Skin, Reed, Synth };

/** The order is saved and sent over the network: new ones go at the end. */
enum class What : uint8_t { Guitar, Piano, Violin, Bansuri, Tabla, ElectricGuitar, Bass, Drums, Saxophone, Synth, Count };
constexpr int WhatCount = int(What::Count);

struct Peak { float Hz = 0.f, Q = 1.f, G = 0.f; };

struct Row
{
	const char* Name = ""; Model M = Model::Pluck;
	int Lo = 40, Hi = 84, Home = 60;        // midi notes; Home = where the first key sits
	int Poly = 8;                           // 1 = one note at a time, and a new one while the last is held slides over
	bool bIndian = false;
	float T0 = 4.f, T1 = 0.4f;              // how long it rings, at the bottom of the sound and at 5 kHz (seconds, at A3)
	float At = 0.15f;                       // where it is plucked, struck or bowed, as a share of the string
	float Edge = 0.3f;                      // milliseconds of touch: a plectrum 0.1, a fingertip 0.6, piano felt 2
	float Twin = 0.f;
	float Stiff = 0.f;                      // how much a thick string bends its overtones sharp
	float Stop = 0.12f;                     // seconds to silence after letting go, 0 = rings on
	float Air = 0.f;                        // breath, bow hair or finger noise
	float Tone = 6000.f;                    // the top end of the bore, the bow or the pickup, hertz
	float Box = 0.f, BoxMs = 1.f, BoxSec = 0.3f;      // the wooden body
	float Dry = 1.f;
	float Pick = 0.f;                       // where the pickup sits, as a share of the string, 0 = none
	float Drive = 0.f, Speaker = 4500.f;    // how hard the amplifier is pushed, 0 = no amplifier; where its speaker stops, hertz
	Peak Body[8] = {};
	float Level = 1.f;
	float Fix[5] = {};                      // cents, measured by the test at five notes from Lo to Hi: what the model is off by
};

inline const Row Rows[WhatCount] = {
	{ .Name = "Acoustic guitar", .Lo = 40, .Hi = 84, .Home = 52, .T0 = 5.5f, .T1 = 0.35f, .At = 0.17f, .Edge = 0.16f, .Twin = 0.7f, .Stiff = 0.00004f, .Stop = 0.12f, .Air = 0.35f,
	  .Box = 0.35f, .BoxMs = 0.9f, .BoxSec = 0.22f, .Dry = 0.55f, .Body = { { 101.f, 14.f, 0.9f }, { 204.f, 16.f, 1.1f }, { 268.f, 18.f, 0.5f }, { 412.f, 14.f, 0.45f }, { 590.f, 10.f, 0.4f }, { 980.f, 6.f, 0.4f }, { 2300.f, 2.f, 0.35f }, { 4200.f, 1.5f, 0.25f } }, .Level = 0.643f },
	{ .Name = "Grand piano", .M = Model::Hammer, .Lo = 21, .Hi = 108, .Home = 60, .Poly = 12, .T0 = 9.f, .T1 = 0.45f, .At = 0.12f, .Edge = 2.1f, .Twin = 1.1f, .Stiff = 0.00035f, .Stop = 0.16f, .Air = 0.5f, .Box = 0.55f, .BoxMs = 1.7f, .BoxSec = 0.5f, .Dry = 0.8f,
	  .Body = { { 62.f, 5.f, 0.5f }, { 108.f, 6.f, 0.5f }, { 190.f, 5.f, 0.4f }, { 330.f, 4.f, 0.3f }, { 560.f, 3.f, 0.25f }, { 1100.f, 2.f, 0.15f } }, .Level = 0.504f },
	{ .Name = "Violin", .M = Model::Bow, .Lo = 55, .Hi = 98, .Home = 67, .Poly = 1, .T0 = 1.5f, .T1 = 0.1f, .At = 0.15f, .Stop = 0.18f, .Air = 0.06f, .Tone = 7000.f, .Box = 0.35f, .BoxMs = 0.5f, .BoxSec = 0.12f, .Dry = 0.35f, .Body = { { 275.f, 14.f, 1.f }, { 455.f, 16.f, 1.1f }, { 545.f, 16.f, 1.1f }, { 840.f, 8.f, 0.6f }, { 1180.f, 7.f, 0.6f }, { 2500.f, 1.6f, 1.0f }, { 3900.f, 3.f, 0.4f } }, .Level = 0.170f, .Fix = { 0.3f, 1.5f, 2.6f, 7.4f, 12.2f } },
	{ .Name = "Bansuri", .M = Model::Flute, .Lo = 57, .Hi = 88, .Home = 64, .Poly = 1, .bIndian = true, .Stop = 0.09f, .Air = 0.20f, .Tone = 2600.f, .Dry = 1.f, .Body = { { 900.f, 2.f, 0.3f } }, .Level = 0.193f, .Fix = { 21.9f, 25.8f, 30.4f, 36.9f, 47.0f } },
	{ .Name = "Tabla", .M = Model::Skin, .Lo = 0, .Hi = 9, .Home = 0, .bIndian = true, .Box = 0.1f, .BoxMs = 0.7f, .BoxSec = 0.15f, .Level = 0.40f },
	{ .Name = "Electric guitar", .Lo = 40, .Hi = 88, .Home = 52, .T0 = 8.f, .T1 = 0.6f, .At = 0.14f, .Edge = 0.13f, .Stiff = 0.00005f, .Stop = 0.1f, .Air = 0.3f, .Pick = 0.09f, .Drive = 5.f, .Speaker = 4600.f,
	  .Body = { { 130.f, 1.2f, 0.35f }, { 2600.f, 1.1f, 0.5f } }, .Level = 0.4f },
	{ .Name = "Bass guitar", .Lo = 28, .Hi = 67, .Home = 40, .Poly = 4, .T0 = 5.f, .T1 = 0.2f, .At = 0.21f, .Edge = 0.6f, .Stiff = 0.00012f, .Stop = 0.09f, .Air = 0.2f, .Pick = 0.17f, .Drive = 1.1f, .Speaker = 3600.f,
	  .Body = { { 85.f, 1.f, 0.4f }, { 750.f, 1.2f, 0.3f } }, .Level = 0.5f },
	{ .Name = "Drum kit", .M = Model::Skin, .Lo = 0, .Hi = 9, .Home = 0, .Box = 0.16f, .BoxMs = 1.6f, .BoxSec = 0.28f, .Level = 0.36f },
	{ .Name = "Saxophone", .M = Model::Reed, .Lo = 46, .Hi = 82, .Home = 60, .Poly = 1, .Stop = 0.11f, .Air = 0.1f, .Tone = 7500.f, .Dry = 0.45f, .Body = { { 560.f, 2.f, 0.6f }, { 1250.f, 2.f, 1.f }, { 2500.f, 2.f, 0.8f } }, .Level = 0.72f },
	{ .Name = "Synth", .M = Model::Synth, .Lo = 24, .Hi = 96, .Home = 60, .Twin = 11.f, .Stop = 0.28f, .Level = 0.2f },
};
inline const Row& RowOf(What W) { return Rows[std::clamp(int(W), 0, WhatCount - 1)]; }
}
