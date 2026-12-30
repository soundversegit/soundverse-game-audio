// soundverse.cpp  soundverse.h over the engine. No thought of its own: it turns C into the calls of engine.h and cloud.h, and lets
//                 nothing through that a caller in another language could get wrong (no engine, a number that is none, a bad text).
#ifndef SV_BUILD
#define SV_BUILD
#endif
#include "soundverse.h"

#if defined(__wasm__) && !defined(_REENTRANT)
// WebAssembly without threads has no std::mutex, and nobody to lock out either. cloud.h asks for one.
#include <mutex>
namespace std { struct mutex { void lock() {} void unlock() {} }; }
#endif

#include "soundverse/cloud.h"
#include "soundverse/engine.h"
#include "soundverse/hands.h"

#include <cstdlib>
#include <new>

using namespace soundverse;

struct sv_engine
{
	explicit sv_engine(float Rate) : E(Rate), Net(E, [this](const cloud::Request& R, cloud::Answer Then) { Ask(R, std::move(Then)); }) {}
	void Ask(const cloud::Request& R, cloud::Answer Then) { if (++Last == 0) { ++Last; } Wait.push_back({ Last, false, R, std::move(Then) }); }

	struct Question { uint32_t Id; bool bTold; cloud::Request R; cloud::Answer Then; };
	std::vector<Question> Wait; cloud::Request Now; uint32_t Last = 0;
	Engine E; cloud::Cloud Net;
};

namespace
{
How From(const sv_how* H)
{
	How W;
	if (!H) { return W; }
	sv_how S; sv_how_default(&S);
	std::memcpy(static_cast<void*>(&S), H, std::min<size_t>(H->size >= sizeof(uint32_t) ? H->size : sizeof(uint32_t), sizeof(S)));
	W.Gain = S.gain; W.Pan = S.pan; W.Pitch = S.pitch; W.DelaySec = S.delay; W.FadeInSec = S.fade_in; W.bLoop = S.loop != 0;
	W.On = S.bus >= 0 && S.bus < static_cast<int>(Bus::Count) ? static_cast<Bus>(S.bus) : Bus::Effects; W.bPlaced = S.placed != 0;
	W.At = { S.x, S.y, S.z }; W.Vel = { S.vx, S.vy, S.vz }; W.Near = S.near_m; W.Far = S.far_m;
	return W;
}
play::Setup Of(int32_t Instrument, int32_t Root, int32_t Scale, int32_t Octave)
{
	play::Setup S; S.Kind = static_cast<play::What>(std::clamp(Instrument, 0, play::WhatCount - 1)); S.Root = static_cast<uint8_t>(((Root % 12) + 12) % 12);
	S.ScaleNo = static_cast<uint8_t>(std::clamp(Scale, 0, play::ScaleCount - 1)); S.Octave = static_cast<int8_t>(std::clamp(Octave, -3, 3));
	return S;
}
void Do(sv_engine* S, int32_t P, play::Act A, uint8_t Key, uint8_t Value, float Delay = 0.f) { if (S) { play::Event E; E.A = A; E.Key = Key; E.Value = Value; S->E.PlayEvent(P, E, Delay); } }
uint8_t KeyOf(int32_t Key) { return static_cast<uint8_t>(std::clamp(Key, 0, 99)); }
}

extern "C" {
int32_t sv_version(void) { return SV_VERSION; }
sv_engine* sv_create(float Rate) { return new (std::nothrow) sv_engine(Rate); }
void sv_destroy(sv_engine* S) { delete S; }

void sv_render(sv_engine* S, float* Out, int32_t Frames)
{
	if (!Out || Frames <= 0) { return; }
	if (S) { S->E.Render(Out, Frames); } else { std::memset(Out, 0, sizeof(float) * 2 * static_cast<size_t>(Frames)); }
}
void sv_render_split(sv_engine* S, float* Left, float* Right, int32_t Frames)
{
	float Both[512];
	for (int F = 0; Left && Right && F < Frames; )
	{
		const int N = std::min(Frames - F, 256);
		sv_render(S, Both, N);
		for (int I = 0; I < N; ++I) { Left[F + I] = Both[2 * I]; Right[F + I] = Both[2 * I + 1]; }
		F += N;
	}
}

void sv_tick(sv_engine* S, float Seconds) { if (S) { S->E.Tick(); S->Net.Tick(Seconds); } }
void sv_ears(sv_engine* S, float X, float Y, float Z, float Rx, float Ry, float Rz, float Vx, float Vy, float Vz) { if (S) { S->E.SetEars({ { X, Y, Z }, { Rx, Ry, Rz }, { Vx, Vy, Vz } }); } }
void sv_volume(sv_engine* S, int32_t On, float Gain) { if (S && On >= 0 && On < static_cast<int>(Bus::Count)) { S->E.SetVolume(static_cast<Bus>(On), Gain); } }

int32_t sv_sound_count(void) { return sounds::Count; }
const char* sv_sound_name(int32_t I) { return I >= 0 && I < sounds::Count ? sounds::Names[I] : ""; }
int32_t sv_named(const char* Name) { return Engine::Named(Name); }
const char* sv_why(const char* Name) { return Engine::Why(Name); }
int32_t sv_add_wav(sv_engine* S, const uint8_t* Bytes, uint32_t Size) { base::Clip C; return S && Bytes && ReadWav(Bytes, Size, C) ? S->E.Add(std::move(C)) : -1; }
int32_t sv_add_pcm(sv_engine* S, const int16_t* Data, int32_t Frames, int32_t Channels, float Rate)
{
	if (!S || !Data || Frames < 2 || Channels < 1 || Channels > 2 || !(Rate >= 1000.f && Rate <= 192000.f)) { return -1; }
	base::Clip C; C.Channels = Channels; C.Rate = Rate; C.Data.assign(Data, Data + static_cast<size_t>(Frames) * static_cast<size_t>(Channels));
	return S->E.Add(std::move(C));
}
void sv_how_default(sv_how* H)
{
	if (!H) { return; }
	const How W; *H = sv_how();
	H->size = sizeof(sv_how); H->gain = W.Gain; H->pan = W.Pan; H->pitch = W.Pitch; H->bus = static_cast<int32_t>(W.On); H->near_m = W.Near; H->far_m = W.Far;
}
sv_handle sv_play(sv_engine* S, int32_t Sound, const sv_how* H) { return S ? S->E.Play(Sound, From(H)) : 0; }
int32_t sv_is_playing(const sv_engine* S, sv_handle H) { return S && S->E.IsPlaying(H) ? 1 : 0; }
void sv_move(sv_engine* S, sv_handle H, float X, float Y, float Z, float Vx, float Vy, float Vz) { if (S) { S->E.Move(H, { X, Y, Z }, { Vx, Vy, Vz }); } }
void sv_change(sv_engine* S, sv_handle H, float Gain, float Pitch) { if (S) { S->E.Change(H, Gain, Pitch); } }
void sv_stop(sv_engine* S, sv_handle H, float Fade) { if (S) { S->E.Stop(H, Fade); } }

int32_t sv_instrument_count(void) { return play::WhatCount; }
const char* sv_instrument_name(int32_t I) { return I >= 0 && I < play::WhatCount ? play::Rows[I].Name : ""; }
int32_t sv_scale_count(void) { return play::ScaleCount; }
const char* sv_scale_name(int32_t I) { return I >= 0 && I < play::ScaleCount ? play::Scales[I].Name : ""; }
int32_t sv_note(int32_t Instrument, int32_t Root, int32_t Scale, int32_t Octave, int32_t Degree)
{
	const play::Setup P = Of(Instrument, Root, Scale, Octave); const play::Row& R = play::RowOf(P.Kind);
	if (R.M == play::Model::Skin) { return ((Degree % play::Pads) + play::Pads) % play::Pads; }      // a drum has strokes, not notes
	return play::Fold(play::NoteOf(P, std::clamp(Degree, -70, 70)), R);
}
int32_t sv_open_player(sv_engine* S) { return S ? S->E.OpenPlayer() : -1; }
void sv_set_player(sv_engine* S, int32_t P, int32_t Instrument, int32_t Root, int32_t Scale) { if (S) { S->E.SetPlayer(P, Of(Instrument, Root, Scale, 0)); } }
void sv_place_player(sv_engine* S, int32_t P, float X, float Y, float Z) { if (S) { S->E.PlacePlayer(P, { X, Y, Z }); } }
int32_t sv_press(sv_engine* S, int32_t P, int32_t Key, int32_t Midi, float Strength, float Delay) { return S && S->E.Press(P, KeyOf(Key), Midi, Strength, Delay) ? 1 : 0; }
void sv_release(sv_engine* S, int32_t P, int32_t Key, float Delay) { if (S) { S->E.Release(P, KeyOf(Key), Delay); } }
void sv_bend(sv_engine* S, int32_t P, float Semis) { Do(S, P, play::Act::Bend, 0, play::PackBend(std::isfinite(Semis) ? Semis : 0.f)); }
void sv_breath(sv_engine* S, int32_t P, float Amount) { Do(S, P, play::Act::Breath, 0, play::Pack01(std::isfinite(Amount) ? Amount : 0.f)); }
void sv_pedal(sv_engine* S, int32_t P, int32_t Down) { Do(S, P, play::Act::Pedal, 0, Down ? 255 : 0); }
void sv_close_player(sv_engine* S, int32_t P, float Ring) { if (S) { S->E.ClosePlayer(P, Ring); } }

int32_t sv_make(sv_engine* S, int32_t Kind, const char* Text, const char* Lyrics, float Seconds, int32_t Variant)
{
	if (!S || !Text || Kind < SV_EFFECT || Kind > SV_SONG) { return -1; }
	cloud::Wish W; W.Kind = static_cast<cloud::What>(Kind); W.Text = Text; W.Lyrics = Lyrics ? Lyrics : ""; W.Seconds = Seconds; W.Variant = std::max(1, Variant);
	return S->Net.Make(W);
}
int32_t sv_made_state(const sv_engine* S, int32_t I) { return S ? static_cast<int32_t>(S->Net.Look(I)) : SV_NONE; }
const char* sv_made_why(const sv_engine* S, int32_t I) { return S ? S->Net.Why(I).c_str() : ""; }
const char* sv_made_link(const sv_engine* S, int32_t I) { return S ? S->Net.Link(I).c_str() : ""; }
sv_handle sv_play_made(sv_engine* S, int32_t I, const sv_how* H, int32_t Instead) { return S ? S->Net.Play(I, From(H), Instead) : 0; }
uint32_t sv_next_request(sv_engine* S)
{
	if (!S) { return 0; }
	for (sv_engine::Question& Q : S->Wait) { if (!Q.bTold) { Q.bTold = true; S->Now = Q.R; return Q.Id; } }
	return 0;
}
const char* sv_request_method(const sv_engine* S) { return S ? S->Now.Method.c_str() : ""; }
const char* sv_request_path(const sv_engine* S) { return S ? S->Now.Path.c_str() : ""; }
const char* sv_request_body(const sv_engine* S) { return S ? S->Now.Body.c_str() : ""; }
void sv_answer(sv_engine* S, uint32_t Id, int32_t Status, const uint8_t* Body, uint32_t Size)
{
	for (size_t I = 0; S && I < S->Wait.size(); ++I)
	{
		if (S->Wait[I].Id != Id) { continue; }
		const cloud::Answer Then = std::move(S->Wait[I].Then);
		S->Wait.erase(S->Wait.begin() + static_cast<std::ptrdiff_t>(I));
		cloud::Reply R; R.Code = Status; if (Body && Size) { R.Body.assign(Body, Body + Size); }
		Then(std::move(R));
		return;
	}
}

int32_t sv_sounding(const sv_engine* S) { return S ? S->E.Sounding() : 0; }
int32_t sv_players(const sv_engine* S) { return S ? S->E.Playing() : 0; }
uint32_t sv_lost(const sv_engine* S) { return S ? S->E.Lost() : 0; }
float sv_peak(const sv_engine* S) { return S ? S->E.Peak() : 0.f; }
void* sv_alloc(uint32_t Bytes) { return std::malloc(Bytes); }
void sv_free(void* P) { std::free(P); }
}
