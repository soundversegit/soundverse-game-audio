// engine.h       the Soundverse Game Audio Engine: every sound of a game through one door. Recordings of your own, a hundred free sound effects,
//                instruments that are played and not replayed, and whatever Soundverse makes for you (cloud.h) are mixed here,
//                placed around the listener, and come out as one pair of channels.
//
//                Two threads use it. The GAME thread calls everything except Render; the SOUND thread calls Render and
//                nothing else. Neither ever waits for the other, and Render never allocates, locks or frees.
//
//                    soundverse::Engine Sound(48000.f);
//                    Sound.Play(Sound.Named("Crash"), { .bPlaced = true, .At = { 12, 3, 0 } });
//                    const int Me = Sound.OpenPlayer();                           // an instrument in somebody's hands
//                    Sound.SetPlayer(Me, { .Kind = soundverse::play::What::Violin });
//                    Sound.Press(Me, 0, 62, 0.8f);
//                    Sound.Render(Buffer, 512);                                   // on the sound thread
//
//                Plain C++20, no other library. Places are in metres; which way the axes point is up to you, as long as
//                Ears::Right points out of the listener's right ear.
#pragma once

#include "clip.h"
#include "hands.h"
#include "sampler.h"
#include "sounds.h"
#include "voices.h"
#include "wav.h"

#include <array>
#include <atomic>
#include <deque>
#include <memory>
#include <unordered_map>
#include <vector>

namespace soundverse
{
struct Vec { double X = 0.0, Y = 0.0, Z = 0.0; };

/** Whoever listens. Right: a line one long out of the right ear. */
struct Ears { Vec At, Right = { 0.0, 1.0, 0.0 }, Vel; };

enum class Bus : uint8_t { World, Music, Effects, Speech, Count };

/** How a sound is played. Placed: it comes from At and Pan is worked out; otherwise it is simply there, at Pan. */
struct How
{
	float Gain = 1.f, Pan = 0.f, Pitch = 1.f;
	float DelaySec = 0.f, FadeInSec = 0.f;
	bool bLoop = false;
	Bus On = Bus::Effects;
	bool bPlaced = false;
	Vec At{}, Vel{};                     // metres, metres a second
	float Near = 4.f, Far = 80.f;        // full loudness up to Near metres, half for every doubling, nothing from Far on
};

using Handle = uint32_t;      // one sound that is playing; 0 = none

/** Your own code as a sound. Render is called on the sound thread: write Frames samples, one channel, and don't wait for anything. */
class Maker
{
public:
	virtual ~Maker() = default;
	virtual void Render(float* Out, int Frames, float Rate) = 0;
	virtual bool Done() const { return false; }
};

/** Where a sound is heard: how loud, from which side, at which pitch. The game may ask this too. */
inline base::Voice Hear(const Ears& E, const Vec& At, const Vec& Vel, float Near, float Far)
{
	const double X = At.X - E.At.X, Y = At.Y - E.At.Y, Z = At.Z - E.At.Z, Metres = std::sqrt(X * X + Y * Y + Z * Z);
	base::Voice V;
	V.Gain = base::Fall(static_cast<float>(Metres), Near, Far);
	if (Metres > 0.01)
	{
		// Right beside your head a sound is on both sides at once, further off it has one.
		V.Pan = static_cast<float>((X * E.Right.X + Y * E.Right.Y + Z * E.Right.Z) / Metres) * 0.9f * std::min(1.f, static_cast<float>(Metres / 3.0));
		V.Pitch = base::Doppler(static_cast<float>(((E.Vel.X - Vel.X) * X + (E.Vel.Y - Vel.Y) * Y + (E.Vel.Z - Vel.Z) * Z) / Metres));
	}
	return V;
}

/** The newest of something, handed from one thread to another. Writing never waits; what was not read in time is gone. */
template <class T> class Mailbox
{
public:
	void Write(const T& V) { Slot[Back] = V; Back = Middle.exchange(static_cast<uint8_t>(Back | New), std::memory_order_acq_rel) & 3; }
	bool Read(T& To)
	{
		if ((Middle.load(std::memory_order_relaxed) & New) == 0) { return false; }
		Front = Middle.exchange(Front, std::memory_order_acq_rel) & 3; To = Slot[Front];
		return true;
	}
private:
	static constexpr uint8_t New = 4;
	T Slot[3]; std::atomic<uint8_t> Middle { 1 }; uint8_t Back = 0, Front = 2;
};

/** A line from one thread to one other, first in, first out. */
template <class T, uint32_t Size> class Queue
{
	static_assert((Size & (Size - 1)) == 0, "a power of two");
public:
	bool Push(const T& V)
	{
		const uint32_t H = Head.load(std::memory_order_relaxed);
		if (H - Tail.load(std::memory_order_acquire) >= Size) { return false; }
		Slot[H & (Size - 1)] = V; Head.store(H + 1, std::memory_order_release);
		return true;
	}
	bool Pop(T& To)
	{
		const uint32_t At = Tail.load(std::memory_order_relaxed);
		if (At == Head.load(std::memory_order_acquire)) { return false; }
		To = Slot[At & (Size - 1)]; Tail.store(At + 1, std::memory_order_release);
		return true;
	}
	uint32_t Count() const { return Head.load(std::memory_order_relaxed) - Tail.load(std::memory_order_relaxed); }
private:
	std::array<T, Size> Slot {}; std::atomic<uint32_t> Head { 0 }, Tail { 0 };
};

class Engine
{
public:
	static constexpr int MostSounds = 48, MostPlayers = 16;
	static constexpr float MusicFull = 5.f, MusicFade = 60.f;      // an instrument is at full loudness up to 5 m, and 48 dB down 60 m further

	/** 48000 is what the instruments are tuned and tested at. */
	explicit Engine(float InRate = 48000.f) : Rate(std::clamp(InRate, 16000.f, 192000.f))
	{
		for (int I = 0; I < sounds::Count; ++I) { Sounds.emplace_back(); }      // the hundred free ones: made afresh each time (Play)
		for (Group& G : Groups) { G.Now = G.To = 1.f; }
	}
	Engine(const Engine&) = delete;
	Engine& operator=(const Engine&) = delete;
	float GetRate() const { return Rate; }

	// ================================================================ the game thread
	/** Once a frame, also when nothing happens: sends what found no room before and learns what has ended. */
	void Tick() { Flush(); for (Handle H = 0; Ended.Pop(H); ) { Live.erase(H); } }

	void SetEars(const Ears& E) { EarsNow = E; EarsMail.Write(E); }
	const Ears& GetEars() const { return EarsNow; }
	void SetVolume(Bus On, float Gain) { Command C; C.What = Do::Volume; C.A = static_cast<uint8_t>(On); C.F[0] = Gain; Must(C); }

	// ---- sounds
	/** A recording of your own. The number is what Play wants; it stays for as long as the engine does. */
	int Add(base::Clip Clip) { if (Clip.Frames() < 2) { return -1; } Sound S; S.Clip = std::make_shared<const base::Clip>(std::move(Clip)); Sounds.push_back(std::move(S)); return static_cast<int>(Sounds.size()) - 1; }
	/** One of the hundred free ones by name (effects.h has the list): Rain, Thunder, Footstep, Explosion, Coin ... -1 = it is not one of them. */
	static int Named(const char* Name) { return sounds::Find(Name); }
	/** Empty for the hundred free ones. For any other name: that it needs a Soundverse API key, in words you can show. */
	static const char* Why(const char* Name) { return sounds::Find(Name) >= 0 ? "" : sounds::NeedsKey; }

	/** 0 = not played: no such sound, or far too many at once. */
	Handle Play(int Id, const How& H = {})
	{
		if (Id < 0 || Id >= static_cast<int>(Sounds.size())) { return 0; }
		if (Id < sounds::Count) { return Play(std::make_shared<Free>(static_cast<sounds::Kind>(Id), H.Pitch, Seed += 0x9E3779B9u), H); }
		Command C; C.What = Do::Play; C.P = &Sounds[static_cast<size_t>(Id)]; C.Way = H; C.Id = Next();
		if (!May(C)) { return 0; }
		Live.emplace(C.Id, nullptr);
		return C.Id;
	}
	/** Your own code, until it says Done or you stop it. */
	Handle Play(std::shared_ptr<Maker> M, const How& H = {})
	{
		if (!M) { return 0; }
		Command C; C.What = Do::Play; C.M = M.get(); C.Way = H; C.Id = Next();
		if (!May(C)) { return 0; }
		Live.emplace(C.Id, std::move(M));      // let go of in Tick, never on the sound thread
		return C.Id;
	}
	/** A recording that is let go of when it has been heard: songs, and whatever comes over the network (cloud.h). */
	Handle Play(std::shared_ptr<const base::Clip> T, const How& H = {})
	{
		if (!T || T->Frames() < 2) { return 0; }
		auto S = std::make_shared<Sound>(); S->Clip = std::move(T);
		Command C; C.What = Do::Play; C.P = S.get(); C.Way = H; C.Id = Next();
		if (!May(C)) { return 0; }
		Live.emplace(C.Id, std::move(S));
		return C.Id;
	}
	bool IsPlaying(Handle H) const { return Live.count(H) != 0; }
	void Move(Handle H, const Vec& At, const Vec& Vel = {}) { if (IsPlaying(H)) { Command C; C.What = Do::Move; C.Id = H; C.Way.At = At; C.Way.Vel = Vel; May(C); } }
	void Change(Handle H, float Gain, float Pitch = 1.f) { if (IsPlaying(H)) { Command C; C.What = Do::Change; C.Id = H; C.F[0] = Gain; C.F[1] = Pitch; May(C); } }
	void Stop(Handle H, float FadeSec = 0.02f) { if (IsPlaying(H)) { Command C; C.What = Do::Stop; C.Id = H; C.F[0] = FadeSec; Must(C); } }

	// ---- instruments
	/** An instrument of recordings (sampler.h), for SetPlayer. */
	int Add(play::SampleSet S) { Sets.push_back(std::make_unique<const play::SampleSet>(std::move(S))); return static_cast<int>(Sets.size()) - 1; }
	/** A place for somebody who plays; -1 = all are taken. Until it is placed it sounds as if in your own hands. */
	int OpenPlayer()
	{
		for (int I = 0; I < MostPlayers; ++I)
		{
			Player& P = Players[I];
			if (P.bTaken.load(std::memory_order_acquire)) { continue; }
			if (!P.Voice) { P.Voice = std::make_unique<play::Instrument>(Rate); P.Taped = std::make_unique<play::Sampler>(Rate); }      // nobody else looks at a free one
			P.bTaken.store(true, std::memory_order_relaxed); ++P.Turn;
			Command C; C.What = Do::Open; C.Slot = I; C.Id = P.Turn; Must(C);
			return I;
		}
		return -1;
	}
	/** Which instrument, in which key and scale. SetId: one of your own of recordings instead. */
	void SetPlayer(int Slot, const play::Setup& S, int SetId = -1) { if (Has(Slot)) { Command C; C.What = Do::Set; C.Slot = Slot; C.S = S.Clean(); C.P = SetId >= 0 && SetId < static_cast<int>(Sets.size()) ? Sets[static_cast<size_t>(SetId)].get() : nullptr; Must(C); } }
	void PlacePlayer(int Slot, const Vec& At) { if (Has(Slot)) { Players[Slot].Mail.Write({ Players[Slot].Turn, At }); } }
	/** DelaySec from now, at most a second; two events of the same key never change places. */
	bool PlayEvent(int Slot, const play::Event& E, float DelaySec = 0.f)
	{
		if (!Has(Slot)) { return false; }
		Command C; C.What = Do::Event; C.Slot = Slot; C.E = E; C.F[0] = DelaySec;
		if (E.A == play::Act::Press) { return May(C); }
		Must(C); return true;      // a note that began must be able to end
	}
	bool Press(int Slot, uint8_t Key, int Midi, float Strength, float DelaySec = 0.f) { play::Event E; E.A = play::Act::Press; E.Key = Key; E.Note = static_cast<uint8_t>(std::clamp(Midi, 0, 127)); E.Value = play::Pack01(Strength); return PlayEvent(Slot, E, DelaySec); }
	void Release(int Slot, uint8_t Key, float DelaySec = 0.f) { play::Event E; E.A = play::Act::Release; E.Key = Key; PlayEvent(Slot, E, DelaySec); }
	/** Lets the last note ring for so long, then the place is free again. */
	void ClosePlayer(int Slot, float RingSec = 6.f) { if (Has(Slot)) { Command C; C.What = Do::Close; C.Slot = Slot; C.F[0] = RingSec; Must(C); } }

	// ---- how it is doing, from any thread
	uint32_t Lost() const { return LostCount.load(std::memory_order_relaxed); }                 // sounds that found no room
	uint64_t FramesDone() const { return FrameCount.load(std::memory_order_relaxed); }
	float Peak() const { return PeakNow.load(std::memory_order_relaxed); }                       // of the last Render
	int Sounding() const { return SoundCount.load(std::memory_order_relaxed); }
	int Playing() const { return PlayerCount.load(std::memory_order_relaxed); }

	// ================================================================ the sound thread
	/** Frames of left, right, left, right ... */
	void Render(float* Out, int Frames)
	{
		{ Ears E; if (EarsMail.Read(E)) { Here = E; } }
		for (Command C; Commands.Pop(C); ) { Obey(C); }
		for (Player& P : Players) { Where W; if (P.Mail.Read(W) && P.bOpen && W.Turn == P.Mine) { P.At = W.At; P.bPlaced = true; } }
		float Top = 0.f; int Count = 0, Hands = 0;
		for (int F = 0; F < Frames; )
		{
			const int N = std::min(Frames - F, Chunk);
			std::memset(Mix, 0, sizeof(Mix));
			Hands = 0; for (Player& P : Players) { if (P.bOpen) { ++Hands; Go(P, Mix[static_cast<int>(Bus::Music)], N); } }
			Count = 0; for (Voice& V : Voices) { if (V.Id) { ++Count; Go(V, Mix[static_cast<int>(V.On)], N); } }
			float* To = Out + 2 * F;
			for (int B = 0; B < BusCount; ++B)
			{
				Group& G = Groups[B];
				const float Step = (G.To - G.Now) / static_cast<float>(N);
				for (int I = 0; I < N; ++I)
				{
					if (B == 0) { To[2 * I] = To[2 * I + 1] = 0.f; }
					const float K = Step == 0.f ? G.To : G.Now + Step * static_cast<float>(I + 1);
					To[2 * I] += Mix[B][2 * I] * K; To[2 * I + 1] += Mix[B][2 * I + 1] * K;
				}
				G.Now = G.To;
			}
			for (int I = 0; I < 2 * N; ++I) { To[I] = Ceiling(To[I]); Top = std::max(Top, std::fabs(To[I])); }
			F += N;
		}
		PeakNow.store(Top, std::memory_order_relaxed); SoundCount.store(Count, std::memory_order_relaxed); PlayerCount.store(Hands, std::memory_order_relaxed);
		FrameCount.fetch_add(static_cast<uint64_t>(std::max(0, Frames)), std::memory_order_relaxed);
	}

	/** Untouched up to 0.9; above that loud moments lean on the ceiling instead of breaking against it. */
	static float Ceiling(float X)
	{
		const float A = std::fabs(X);
		if (A <= 0.9f) { return X; }
		return std::isfinite(X) ? std::copysign(0.9f + 0.1f * std::tanh((A - 0.9f) * 10.f), X) : 0.f;
	}

private:
	class Free final : public Maker
	{
	public:
		Free(sounds::Kind K, float Pitch, uint32_t Seed) : S(K, Pitch, Seed) {}
		void Render(float* Out, int Frames, float InRate) override { S.Render(Out, Frames, InRate); }
		bool Done() const override { return S.Done(); }
	private:
		sounds::One S;
	};
	uint32_t Seed = 0x1234567u;
	static constexpr int Chunk = 512, Block = base::Block, BusCount = static_cast<int>(Bus::Count), MostDue = 512;
	static_assert(Chunk % Block == 0 && Block == play::Step, "everything moves in the same steps");

	struct Sound { std::shared_ptr<const base::Clip> Clip; };
	enum class Do : uint8_t { Volume, Play, Move, Change, Stop, Open, Set, Event, Close };
	struct Command
	{
		Do What = Do::Volume; uint8_t A = 0; int Slot = 0; Handle Id = 0; float F[4] = {};
		const void* P = nullptr; Maker* M = nullptr; How Way; play::Setup S; play::Event E;
	};
	struct Where { uint32_t Turn = 0; Vec At; };

	// ---- the game thread's side
	Handle Next() { if (++LastHandle == 0) { ++LastHandle; } return LastHandle; }
	bool Has(int Slot) const { return Slot >= 0 && Slot < MostPlayers && Players[Slot].bTaken.load(std::memory_order_relaxed); }
	void Flush() { while (!Later.empty() && Commands.Push(Later.front())) { Later.pop_front(); } }
	/** One more sound: left out when there is a crowd, so that there is always room to end one. */
	bool May(const Command& C)
	{
		Flush();
		if (!Later.empty() || Commands.Count() > 768 || !Commands.Push(C)) { LostCount.fetch_add(1, std::memory_order_relaxed); return false; }
		return true;
	}
	/** This one has to arrive, if need be a moment later. */
	void Must(const Command& C)
	{
		Flush();
		if (Later.empty() && Commands.Push(C)) { return; }
		if (Later.size() >= 4096)
		{
			// Nobody has called Render for a long while. Notes from back then are of no use to anyone: all hands off instead.
			std::deque<Command> Keep; for (const Command& X : Later) { if (X.What != Do::Event) { Keep.push_back(X); } }
			for (int I = 0; I < MostPlayers; ++I) { if (Has(I)) { Command X; X.What = Do::Event; X.Slot = I; Keep.push_back(X); } }
			Later.swap(Keep);
		}
		Later.push_back(C);
	}

	// ---- the sound thread's side
	struct Group { float Now = 1.f, To = 1.f; };
	struct Voice
	{
		Handle Id = 0; const Sound* S = nullptr; Maker* M = nullptr;
		Bus On = Bus::Effects; bool bPlaced = false, bLoop = false, bOver = false, bLong = false;
		Vec At, Vel; float Near = 4.f, Far = 80.f, Gain = 1.f, Pan = 0.f, Pitch = 1.f;
		double Pos = 0.0; int64_t Wait = 0;
		float Env = 1.f, EnvStep = 0.f; base::Glide L, R; bool bFirst = true;
	};
	struct Due { int64_t At = 0; play::Event E; };
	struct Player
	{
		// the game thread's
		std::atomic<bool> bTaken { false }; uint32_t Turn = 0; Mailbox<Where> Mail;
		// the sound thread's, once it has opened it
		std::unique_ptr<play::Instrument> Voice; std::unique_ptr<play::Sampler> Taped;
		bool bOpen = false, bPlaced = false, bClosing = false, bFirst = true, bHeard = true; uint32_t Mine = 0; Vec At;
		Due Line[MostDue]; int Dues = 0; int64_t LastAt[256] = {}, Clock = 0, CloseAt = 0; base::Glide L, R;
	};

	Voice* Find(Handle H) { for (Voice& V : Voices) { if (V.Id == H) { return &V; } } return nullptr; }

	void Obey(const Command& C)
	{
		switch (C.What)
		{
		case Do::Volume: if (C.A < BusCount) { Groups[C.A].To = base::Finite(C.F[0], 0.f, 4.f); } break;
		case Do::Play: Start(C); break;
		case Do::Move: if (Voice* V = Find(C.Id)) { V->At = C.Way.At; V->Vel = C.Way.Vel; } break;
		case Do::Change: if (Voice* V = Find(C.Id)) { V->Gain = base::Finite(C.F[0], 0.f, 4.f); V->Pitch = base::Finite(C.F[1], 0.05f, 16.f); } break;
		case Do::Stop: if (Voice* V = Find(C.Id)) { V->EnvStep = -1.f / std::max(1.f, base::Finite(C.F[0], 0.f, 30.f) * Rate); if (V->Wait > 0) { V->bOver = true; } } break;
		case Do::Open:
		{
			Player& P = Players[C.Slot];
			P.bOpen = P.bFirst = P.bHeard = true; P.bPlaced = P.bClosing = false; P.Mine = C.Id; P.Dues = 0; P.Clock = 0; P.CloseAt = 0; P.L = P.R = base::Glide();
			for (int64_t& L : P.LastAt) { L = 0; }
			P.Taped->Use(nullptr); P.Voice->Choose(play::What::Guitar);
			break;
		}
		case Do::Set:
		{
			Player& P = Players[C.Slot]; if (!P.bOpen) { break; }
			const play::Scale& S = play::ScaleOf(C.S.ScaleNo);
			P.Voice->SetKey(C.S.Root, S.N, S.Count);
			const play::SampleSet* T = static_cast<const play::SampleSet*>(C.P);
			if (P.Taped->Using() != T || P.Voice->Playing() != C.S.Kind) { P.Dues = 0; P.Taped->Use(T); P.Voice->Choose(C.S.Kind); }
			break;
		}
		case Do::Event:
		{
			Player& P = Players[C.Slot]; if (!P.bOpen) { break; }
			Due D; D.E = C.E; D.At = std::max(P.Clock + static_cast<int64_t>(base::Finite(C.F[0], 0.f, 1.f) * Rate), P.LastAt[C.E.Key]);
			if (P.Dues >= MostDue) { if (C.E.A == play::Act::Press) { break; } Act(P, C.E); break; }      // no line left: an ending ends now
			P.LastAt[C.E.Key] = D.At;
			int I = P.Dues++;
			for (; I > 0 && P.Line[I - 1].At > D.At; --I) { P.Line[I] = P.Line[I - 1]; }
			P.Line[I] = D;
			break;
		}
		case Do::Close:
		{
			Player& P = Players[C.Slot]; if (!P.bOpen) { break; }
			P.bClosing = true; P.CloseAt = P.Clock + static_cast<int64_t>(std::max(0.02f, base::Finite(C.F[0], 0.f, 30.f)) * Rate); P.Dues = 0; P.Voice->AllOff(false); P.Taped->AllOff(false);
			break;
		}
		}
	}

	void Start(const Command& C)
	{
		// A free place, or the quietest one's if that is quieter than this.
		Voice* Best = nullptr; float Least = 1.0e9f;
		for (Voice& V : Voices)
		{
			if (V.Id == 0) { Best = &V; Least = -1.f; break; }
			const float Loud = std::max(V.L.V, V.R.V) * V.Env + (V.bLoop || V.bLong || V.M ? 0.2f : 0.f);
			if (!V.bOver && !V.bFirst && Loud < Least) { Best = &V; Least = Loud; }
		}
		if (!Best || Least > base::Finite(C.Way.Gain, 0.f, 4.f) || (Least >= 0.f && !Ended.Push(Best->Id))) { Refuse(C.Id); return; }
		*Best = Voice(); Voice& V = *Best;
		V.Id = C.Id; V.S = static_cast<const Sound*>(C.P); V.M = C.M; V.On = C.Way.On < Bus::Count ? C.Way.On : Bus::Effects;
		V.bPlaced = C.Way.bPlaced; V.bLoop = C.Way.bLoop; V.At = C.Way.At; V.Vel = C.Way.Vel; V.Near = C.Way.Near; V.Far = C.Way.Far;
		V.Gain = base::Finite(C.Way.Gain, 0.f, 4.f); V.Pan = base::Finite(C.Way.Pan, -1.f, 1.f); V.Pitch = base::Finite(C.Way.Pitch, 0.05f, 16.f);
		V.Wait = static_cast<int64_t>(base::Finite(C.Way.DelaySec, 0.f, 60.f) * Rate);
		if (C.Way.FadeInSec > 0.f) { V.Env = 0.f; V.EnvStep = 1.f / (base::Finite(C.Way.FadeInSec, 0.001f, 60.f) * Rate); }
 if (V.S) { V.bLong = static_cast<float>(V.S->Clip->Frames()) > 10.f * V.S->Clip->Rate; }      // a song that is just fading in keeps its place
	}
	/** Tells the game that a sound is over; when that line is full, again next time. */
	void Refuse(Handle H) { if (!Ended.Push(H)) { LostCount.fetch_add(1, std::memory_order_relaxed); } }

	void Go(Voice& V, float* Out, int Frames)
	{
		const base::Clip* C = V.S ? V.S->Clip.get() : nullptr;
		const bool bWide = C && C->Channels == 2;
		for (int F = 0; F < Frames && !V.bOver; )
		{
			int N = std::min(Frames - F, Block);
			if (V.Wait > 0) { const int Skip = static_cast<int>(std::min<int64_t>(V.Wait, Frames - F)); V.Wait -= Skip; F += Skip; continue; }
			base::Voice W; W.Gain = 1.f; W.Pan = V.Pan;
			if (V.bPlaced) { W = Hear(Here, V.At, V.Vel, V.Near, V.Far); }
			const float G = V.Gain * W.Gain, Side = bWide ? 1.f : 0.5f, Left = G * std::sqrt(Side * (1.f - W.Pan)), Right = G * std::sqrt(Side * (1.f + W.Pan)), Pull = std::clamp(V.Pitch * W.Pitch, 0.02f, 32.f);
			if (V.bFirst) { V.bFirst = false; V.L.V = Left; V.R.V = Right; }
			V.L.To(Left, 0.06f); V.R.To(Right, 0.06f);
			float Mono[Block];
			if (V.M) { V.M->Render(Mono, N, Rate); }
			for (int I = 0; I < N; ++I)
			{
				float A = 0.f, B = 0.f;
				if (V.M) { A = B = std::isfinite(Mono[I]) ? Mono[I] : 0.f; }
				else if (C)
				{
					A = play::Curve(*C, V.Pos, 0, V.bLoop); B = bWide ? play::Curve(*C, V.Pos, 1, V.bLoop) : A;
					V.Pos += static_cast<double>(C->Rate / Rate) * Pull;
					const double End = V.bLoop ? C->Frames() : C->Frames() - 1;
					if (V.Pos >= End) { if (V.bLoop) { V.Pos = std::fmod(V.Pos, End); } else { V.bOver = true; } }
				}
				else { V.bOver = true; }
				if (V.EnvStep != 0.f) { V.Env += V.EnvStep; if (V.Env >= 1.f) { V.Env = 1.f; V.EnvStep = 0.f; } else if (V.Env <= 0.f) { V.Env = 0.f; V.bOver = true; } }
				Out[2 * (F + I)] += A * V.L.Go() * V.Env; Out[2 * (F + I) + 1] += B * V.R.Go() * V.Env;
				if (V.bOver) { break; }
			}
			if (V.M && V.M->Done()) { V.bOver = true; }
			F += N;
		}
		if (V.bOver && Ended.Push(V.Id)) { V.Id = 0; }
	}

	void Act(Player& P, const play::Event& E)
	{
		const bool bTape = P.Taped->Using() != nullptr;
		switch (E.A)
		{
		case play::Act::Press: if (!P.bHeard || P.bClosing) { break; } if (bTape) { P.Taped->Press(E.Key, static_cast<float>(E.Note), play::Open01(E.Value)); } else { P.Voice->Press(E.Key, static_cast<float>(E.Note), play::Open01(E.Value)); } break;
		case play::Act::Release: P.Taped->Release(E.Key); P.Voice->Release(E.Key); break;
		case play::Act::Bend: P.Taped->Bend(play::OpenBend(E.Value)); P.Voice->Bend(play::OpenBend(E.Value)); break;
		case play::Act::Breath: P.Voice->Breath(play::Open01(E.Value)); break;
		case play::Act::Pedal: P.Taped->Pedal(E.Value > 0); P.Voice->Pedal(E.Value > 0); break;
		default:
		{
			P.Taped->AllOff(false); P.Voice->AllOff(false);
			int To = 0; for (int I = 0; I < P.Dues; ++I) { if (P.Line[I].E.A != play::Act::Press || P.Line[I].E.Key < 100) { P.Line[To++] = P.Line[I]; } } P.Dues = To;      // the rest of a strum too
			break;
		}
		}
	}

	void Go(Player& P, float* Out, int Frames)
	{
		base::Voice W; W.Gain = 1.f;
		if (P.bPlaced)
		{
			W = Hear(Here, P.At, {}, 1.0e6f, 2.0e6f);      // only the side; how loud is worked out below
			const double X = P.At.X - Here.At.X, Y = P.At.Y - Here.At.Y, Z = P.At.Z - Here.At.Z;
			const float Off = std::max(0.f, static_cast<float>(std::sqrt(X * X + Y * Y + Z * Z)) - MusicFull) / MusicFade;
			W.Gain = Off < 1.f ? std::pow(10.f, -2.4f * Off) : 0.f;
		}
		const bool bHeard = W.Gain > 0.f;
		if (!bHeard && P.bHeard) { P.Voice->AllOff(true); P.Taped->AllOff(true); }      // out of earshot nobody works for nothing
		P.bHeard = bHeard;
		const float Left = W.Gain * std::sqrt(0.5f * (1.f - W.Pan)), Right = W.Gain * std::sqrt(0.5f * (1.f + W.Pan));
		if (P.bFirst) { P.bFirst = false; P.L.V = Left; P.R.V = Right; }
		float Mono[Chunk];
		for (int F = 0; F < Frames; )
		{
			while (P.Dues > 0 && P.Line[0].At <= P.Clock) { const play::Event E = P.Line[0].E; --P.Dues; std::memmove(static_cast<void*>(P.Line), P.Line + 1, sizeof(Due) * static_cast<size_t>(P.Dues)); Act(P, E); }
			int N = Frames - F;
			if (P.Dues > 0) { N = static_cast<int>(std::clamp<int64_t>(P.Line[0].At - P.Clock, 1, N)); }
			if (bHeard) { if (P.Taped->Using()) { P.Taped->Render(Mono + F, N); } else { P.Voice->Render(Mono + F, N); } }
			F += N; P.Clock += N;
		}
		if (bHeard)
		{
			const int64_t First = P.Clock - Frames; const float Edge = 0.02f * Rate;
			for (int I = 0; I < Frames; ++I)
			{
				if (I % Block == 0) { P.L.To(Left, 0.06f); P.R.To(Right, 0.06f); }
				const float Env = P.bClosing ? std::clamp(static_cast<float>(P.CloseAt - First - I) / Edge, 0.f, 1.f) : 1.f, X = Mono[I] * Env;
				Out[2 * I] += X * P.L.Go(); Out[2 * I + 1] += X * P.R.Go();
			}
		}
		if (P.bClosing && (P.Clock >= P.CloseAt || !bHeard || (P.Voice->Silent() && P.Taped->Silent())))
		{
			P.Voice->AllOff(true); P.Taped->AllOff(true); P.bOpen = false;
			P.bTaken.store(false, std::memory_order_release);
		}
	}

	float Rate;
	// the game thread's
	std::deque<Sound> Sounds; std::vector<std::unique_ptr<const play::SampleSet>> Sets;
	std::unordered_map<Handle, std::shared_ptr<const void>> Live; std::deque<Command> Later; Ears EarsNow; Handle LastHandle = 0;
	// between the two
	Queue<Command, 1024> Commands; Queue<Handle, 2048> Ended; Mailbox<Ears> EarsMail;
	std::atomic<uint32_t> LostCount { 0 }; std::atomic<uint64_t> FrameCount { 0 }; std::atomic<float> PeakNow { 0.f }; std::atomic<int> SoundCount { 0 }, PlayerCount { 0 };
	// the sound thread's
	Ears Here; Group Groups[BusCount]; Voice Voices[MostSounds]; Player Players[MostPlayers]; base::Noise Dice; float Mix[BusCount][2 * Chunk];
};
} // namespace soundverse
