// hands.h        from keys and buttons to notes: scales and ragas, the two keyboard layouts, chords, what goes over the network
//                and when a note from far away is played. Plain C++ without Unreal.
#pragma once

#include "instruments.h"

namespace soundverse::play
{
struct Scale { const char* Name; int Count; int N[7]; };
/** Sent and saved by number: new ones go at the end. */
inline const Scale Scales[] = {
	{ "Major", 7, { 0, 2, 4, 5, 7, 9, 11 } }, { "Minor", 7, { 0, 2, 3, 5, 7, 8, 10 } }, { "Major, five notes", 5, { 0, 2, 4, 7, 9 } }, { "Minor, five notes", 5, { 0, 3, 5, 7, 10 } }, { "Blues", 6, { 0, 3, 5, 6, 7, 10 } },
	{ "Raga Yaman", 7, { 0, 2, 4, 6, 7, 9, 11 } }, { "Raga Bhairav", 7, { 0, 1, 4, 5, 7, 8, 11 } }, { "Raga Bhairavi", 7, { 0, 1, 3, 5, 7, 8, 10 } }, { "Raga Kafi", 7, { 0, 2, 3, 5, 7, 9, 10 } }, { "Raga Bhupali", 5, { 0, 2, 4, 7, 9 } }, { "Raga Malkauns", 5, { 0, 3, 5, 8, 10 } },
};
constexpr int ScaleCount = int(sizeof(Scales) / sizeof(Scales[0]));
inline const Scale& ScaleOf(int I) { return Scales[((I % ScaleCount) + ScaleCount) % ScaleCount]; }
inline const char* NoteName(int Midi) { static const char* const N[12] = { "C", "C sharp", "D", "E flat", "E", "F", "F sharp", "G", "A flat", "A", "B flat", "B" }; return N[((Midi % 12) + 12) % 12]; }

constexpr int Whites = 10, Blacks = 7;      // A S D F G H J K L ; and W E T Y U O P

/** Everything about how someone plays now. Root 0..11. */
struct Setup
{
	What Kind = What::Guitar; uint8_t Root = 2, ScaleNo = 0; int8_t Octave = 0; bool bPiano = false;
	/** The same setup, with nothing in it that a broken or dishonest client could have put there. */
	Setup Clean() const { Setup S = *this; S.Kind = What(std::min(int(Kind), WhatCount - 1)); S.Root = uint8_t(Root % 12); S.ScaleNo = uint8_t(ScaleNo % ScaleCount); S.Octave = int8_t(std::clamp(int(Octave), -3, 3)); return S; }
};

/** The name a musician gives this note in the key being played: G sharp in Raga Yaman on D, never A flat. */
inline const char* NoteName(int Midi, const Setup& S)
{
	static const char* const Names[7][3] = { { "C flat", "C", "C sharp" }, { "D flat", "D", "D sharp" }, { "E flat", "E", "E sharp" }, { "F flat", "F", "F sharp" }, { "G flat", "G", "G sharp" }, { "A flat", "A", "A sharp" }, { "B flat", "B", "B sharp" } };
	static constexpr int Letter[12] = { 0, 0, 1, 2, 2, 3, 3, 4, 5, 5, 6, 6 }, White7[7] = { 0, 2, 4, 5, 7, 9, 11 };
	if (S.bPiano) { return NoteName(Midi); }
	const Scale& C = ScaleOf(S.ScaleNo); bool bFourth = false; for (int I = 0; I < C.Count; ++I) { bFourth |= C.N[I] == 5; }
	const int Above = (((Midi - int(S.Root)) % 12) + 12) % 12, Degree[12] = { 0, 1, 1, 2, 2, 3, bFourth ? 4 : 3, 4, 5, 5, 6, 6 };
	const int L = (Letter[S.Root % 12] + Degree[Above]) % 7, Off = ((Midi - White7[L]) % 12 + 18) % 12 - 6;
	return Off < -1 || Off > 1 ? NoteName(Midi) : Names[L][Off + 1];
}

/** The root note nearest to where the instrument is at home. */
inline int BaseOf(const Setup& S) { const Row& R = RowOf(S.Kind); int B = R.Home - ((R.Home % 12) - int(S.Root) + 12) % 12; if (R.Home - B > 6) { B += 12; } return B + 12 * S.Octave; }
inline int Fold(int Midi, const Row& R) { while (Midi < R.Lo) { Midi += 12; } while (Midi > R.Hi) { Midi -= 12; } return Midi; }

/** Step of the scale (0 = the root, may be negative or run over several octaves) as a midi note. */
inline int NoteOf(const Setup& S, int Degree)
{
	const Scale& C = ScaleOf(S.ScaleNo); const int Oct = Degree >= 0 ? Degree / C.Count : -((C.Count - 1 - Degree) / C.Count);
	return BaseOf(S) + 12 * Oct + C.N[Degree - Oct * C.Count];
}

/** White key number I. In the easy layout every key is a note of the scale, so nothing can be wrong; in the piano layout they are the white keys from C. -1 = no note. */
inline int White(const Setup& S, int I)
{
	const Row& R = RowOf(S.Kind);
	if (I < 0 || I >= Whites) { return -1; }
	if (R.M == Model::Skin) { return I; }
	static constexpr int Steps[Whites] = { 0, 2, 4, 5, 7, 9, 11, 12, 14, 16 };
	const int M = S.bPiano ? R.Home - R.Home % 12 + 12 * S.Octave + Steps[I] : NoteOf(S, I);
	return Fold(M, R);
}
/** The black keys of the piano layout. In the easy layout: the same steps an octave up. */
inline int Black(const Setup& S, int I)
{
	const Row& R = RowOf(S.Kind);
	if (I < 0 || I >= Blacks) { return -1; }
	if (R.M == Model::Skin) { return I; }
	static constexpr int Steps[Blacks] = { 1, 3, 6, 8, 10, 13, 15 };
	return Fold(S.bPiano ? R.Home - R.Home % 12 + 12 * S.Octave + Steps[I] : NoteOf(S, I + ScaleOf(S.ScaleNo).Count), R);
}

/** The chord on step I of the scale: every second note, and on strings spread the way a hand lays them. Returns how many notes. */
inline int Chord(const Setup& S, int I, int* To, int Room)
{
	const Row& R = RowOf(S.Kind);
	if (R.M == Model::Skin || I < 0 || I > 6 || Room < 1) { return 0; }
	if (R.Poly == 1 || S.Kind == What::Bass) { To[0] = Fold(NoteOf(S, I), R); return 1; }
	const bool bFive = ScaleOf(S.ScaleNo).Count < 7; const int Skip = bFive ? 1 : 2, Want = std::min({ Room, R.Poly, R.M == Model::Pluck ? (false ? 3 : 5) : 4 });
	int N = 0;
	if (R.M == Model::Pluck) { static constexpr int Lay[5] = { 0, 2, 3, 4, 5 };      // the first three alone are root, fifth and octave
		for (int k = 0; k < Want; ++k) { const int Third = Lay[k] % 3, Up = Lay[k] / 3; To[N++] = Fold(NoteOf(S, I + Third * Skip) + 12 * Up, R); } }
	else { To[N++] = Fold(NoteOf(S, I) - 12, R); for (int k = 0; N < Want && k < 3; ++k) { To[N++] = Fold(NoteOf(S, I + k * Skip), R); } }
	std::sort(To, To + N); return int(std::unique(To, To + N) - To);
}
inline float Strum(const Row& R, float Vel) { return R.M == Model::Pluck ? 0.010f + 0.028f * (1.f - Vel) : 0.f; }

// ------------------------------------------------------------------------------------------------ over the network
enum class Act : uint8_t { Press, Release, Bend, Breath, Pedal, AllOff };

/** One thing a player did. Ms = the server's clock in milliseconds, wrapping around. */
struct Event { uint32_t Ms = 0; Act A = Act::AllOff; uint8_t Key = 0; uint8_t Note = 60; uint8_t Value = 200; };

inline uint8_t Pack01(float V) { return uint8_t(std::lround(std::clamp(V, 0.f, 1.f) * 255.f)); }
inline float Open01(uint8_t V) { return float(V) / 255.f; }
inline uint8_t PackBend(float Semis) { return uint8_t(std::lround(std::clamp(Semis, -7.f, 7.f) / 7.f * 127.f) + 128); }
inline float OpenBend(uint8_t V) { return std::clamp((float(V) - 128.f) / 127.f, -1.f, 1.f) * 7.f; }

/** What the server lets through: at most Most events a second, a short burst allowed; time stamps only from just now (a strum lies a little ahead). */
struct Gate
{
	float Left = 40.f; double Last = -1.0;
	bool Pass(double Now, int Count, float PerSecond = 90.f, float Burst = 40.f)
	{
		if (Last >= 0.0) { Left = std::min(Burst, Left + float(Now - Last) * PerSecond); }
		Last = Now; if (Count < 0 || float(Count) > Left) { return false; } Left -= float(Count); return true;
	}
};
inline uint32_t Honest(uint32_t Said, uint32_t Now) { const int32_t D = int32_t(Said - Now); return D > 250 || D < -600 ? Now : Said; }

/** Others hear a player a fixed moment late, so every note keeps its place in the rhythm however unevenly the network brings it. Milliseconds from now, never negative. */
struct Late
{
	float Behind = 140.f;
	float In(uint32_t Ms, uint32_t Now)
	{
		const float Took = float(int32_t(Now - Ms));
		// If notes come later than that, the moment grows at once; if they come early again, it shrinks slowly.
		if (Took + 15.f > Behind) { Behind = std::min(Took + 25.f, 500.f); } else { Behind = std::max(140.f, Behind - 0.25f); }
		return std::max(0.f, Behind - Took);
	}
};
}
