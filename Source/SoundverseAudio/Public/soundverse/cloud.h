// cloud.h        sounds made to order by the Soundverse API, and songs and playlists, played through the engine. Optional: leave
//                this file out and nothing in the engine ever touches a network.
//
//                The game never talks to Soundverse itself, because that takes an API key and a key inside a game is a key
//                given away. It talks to a relay (tools/relay.py), a small server of your own that holds the key, asks
//                Soundverse, keeps what was made and hands it out.
//
//                    soundverse::cloud::Cloud Net(Sound, MyFetch);              // MyFetch: your own way to reach the relay
//                    const int Door = Net.Make({ .Text = "a heavy wooden door slams shut", .Seconds = 2.f });      // while loading
//                    ...
//                    Net.Play(Door, { .bPlaced = true, .At = { 4, 0, 1 } }, Sound.Named("Thud"));      // the moment it slams
//                    Net.Tick(Dt);                                              // once a frame
//
//                Making a sound takes from seconds to minutes. So ask early, and give Play a stand-in: the event is heard
//                when it happens, with the made sound if it is here and with the stand-in if it isn't. Never late.
//
//                Everything here belongs to the game thread, except the answer to a Fetch, which may come from any.
#pragma once

#include "engine.h"
#include "json.h"

#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

namespace soundverse::cloud
{
enum class What : uint8_t { Effect, Music, Song };
enum class State : uint8_t { None, Waiting, Ready, Failed, Locked };      // Locked: a Soundverse API key or its monthly plan is missing. Why says which, Link where to get it

/** What to send to the relay. Path begins with a slash; a Body is JSON. */
struct Request { std::string Method, Path, Body; };
/** Code: the HTTP status, 0 = no answer at all. */
struct Reply { int Code = 0; std::vector<uint8_t> Body; };
using Answer = std::function<void(Reply)>;
/** Your own way to reach the relay. Call the answer once, from whichever thread you like; big sounds are unpacked on that thread. */
using Fetch = std::function<void(const Request&, Answer)>;
/** Reads a sound file that isn't a WAV, if you have a reader for it. */
using Decoder = std::function<bool(const uint8_t*, size_t, base::Clip&)>;

/** A sound you would like to have. The same wish is made, and paid for, once: ask as often as you like. */
struct Wish
{
	What Kind = What::Effect;
	std::string Text;              // what it should sound like
	std::string Lyrics;            // a song needs them
	float Seconds = 0.f;           // 0 = as long as it gets
	int Variant = 1;               // 2, 3 ...: another take of the same
};
/** By and Licence come with every song: show them where your players can see them. */
struct Song { std::string Id, Title, By, Licence, Link; float Seconds = 0.f; };
/** Whether new sounds can be made. Why and Link are for you, the maker of the game, and not for your players: only you can pay for the plan. */
struct Unlock { bool bOpen = false; std::string Why, Link; };
struct Playlist { std::string Id, Title, By; std::vector<Song> Songs; };
using Tape = std::shared_ptr<const base::Clip>;

/** Cuts off the silence before a sound begins, so that it is heard the moment it is played. */
inline void TrimStart(base::Clip& C)
{
	int Top = 0; for (const int16_t V : C.Data) { Top = std::max(Top, std::abs(static_cast<int>(V))); }
	const int Heard = std::max(40, Top / 50);      // 34 dB below the loudest moment
	size_t At = 0; while (At < C.Data.size() && std::abs(static_cast<int>(C.Data[At])) < Heard) { ++At; }
	const size_t Edge = static_cast<size_t>(0.002f * C.Rate) * static_cast<size_t>(C.Channels);
	At = At > Edge ? (At - Edge) / static_cast<size_t>(C.Channels) * static_cast<size_t>(C.Channels) : 0;
	if (At > 0 && At + 2 * static_cast<size_t>(C.Channels) <= C.Data.size()) { C.Data.erase(C.Data.begin(), C.Data.begin() + static_cast<std::ptrdiff_t>(At)); }
	for (size_t I = 0; At > 0 && I < Edge && I < C.Data.size(); ++I) { C.Data[I] = static_cast<int16_t>(C.Data[I] * static_cast<int>(I) / static_cast<int>(Edge)); }      // no click where it was cut
}

class Cloud
{
public:
	static constexpr int MostAtOnce = 4, MostTries = 6;
	static constexpr float LookEvery = 3.f, GiveUpAfter = 900.f, NoAnswerAfter = 300.f;      // seconds

	Cloud(Engine& InSound, Fetch InNet, Decoder InDecode = {}) : Sound(InSound), Net(std::move(InNet)), Decode(std::move(InDecode)), Mail(std::make_shared<Box>()) {}
	Cloud(const Cloud&) = delete;
	Cloud& operator=(const Cloud&) = delete;

	/** Once a frame. */
	void Tick(float Dt)
	{
		Dt = base::Finite(Dt, 0.f, 10.f);
		std::vector<Letter> In;
		{ std::lock_guard<std::mutex> Hold(Mail->Lock); In.swap(Mail->In); }
		for (Letter& L : In) { Arrived(L); }
		for (size_t I = 0; I < Wishes.size(); ++I)
		{
			Made& W = Wishes[I];
			if (W.Now != State::Waiting) { continue; }
			W.Age += Dt;
			if (W.Age > GiveUpAfter) { Fail(W, "it took too long"); continue; }
			if (W.NextLook > 0.f && (W.NextLook -= Dt) <= 0.f) { Query(I, { "GET", "/v1/make/" + W.Id, {} }); }
		}
		for (size_t I = 0; I < Calls.size(); ++I) { Call& C = Calls[I]; if (C.Sent != 0 && (C.Age += Dt) > NoAnswerAfter) { Letter L; L.Sent = C.Sent; Arrived(L); break; } }
		for (Call& C : Calls) { if (C.Sent == 0) { C.Wait = std::max(0.f, C.Wait - Dt); } }
		Send();
	}

	// ================================================================ sounds made to order
	/** Asks for it and gives you its number at once; -1 = the wish is empty. */
	int Make(const Wish& W)
	{
		if (W.Text.empty() || (W.Kind == What::Song && W.Lyrics.empty())) { return -1; }
		for (size_t I = 0; I < Wishes.size(); ++I) { if (Same(Wishes[I].Want, W) && Wishes[I].Now != State::Failed && Wishes[I].Now != State::Locked) { return static_cast<int>(I); } }
		static const char* const Names[] = { "effect", "music", "song" };
		Made M; M.Want = W; M.Now = State::Waiting; Wishes.push_back(std::move(M));
		std::string Body = "{\"kind\":\"" + std::string(Names[static_cast<int>(W.Kind)]) + "\",\"text\":" + Json::Quote(W.Text);
		if (!W.Lyrics.empty()) { Body += ",\"lyrics\":" + Json::Quote(W.Lyrics); }
		if (W.Seconds > 0.f) { const int Tenths = static_cast<int>(std::lround(base::Finite(W.Seconds, 0.f, 600.f) * 10.f)); Body += ",\"seconds\":" + std::to_string(Tenths / 10) + "." + std::to_string(Tenths % 10); }
		Body += ",\"variant\":" + std::to_string(std::clamp(W.Variant, 1, 99)) + "}";
		Query(Wishes.size() - 1, { "POST", "/v1/make", std::move(Body) });
		Send();
		return static_cast<int>(Wishes.size()) - 1;
	}
	State Look(int Id) const { return Has(Id) ? Wishes[static_cast<size_t>(Id)].Now : State::None; }
	/** Why it failed, in words. Empty as long as it hasn't. */
	const std::string& Why(int Id) const { static const std::string None; return Has(Id) ? Wishes[static_cast<size_t>(Id)].Why : None; }
	/** Locked: the page where that changes, a monthly plan or a key at Soundverse. */
	const std::string& Link(int Id) const { static const std::string None; return Has(Id) ? Wishes[static_cast<size_t>(Id)].Link : None; }
	/** Asks the relay whether new sounds can be made: does it have a key, and does a monthly plan run on it? */
	void AskUnlock(std::function<void(const Unlock&)> Then)
	{
		Ask({ "GET", "/v1/unlock", {} }, false, 0, [Then = std::move(Then)](int Code, const Json& J, Tape)
		{
			const std::string No = Trouble(Code, J);
			Then({ No.empty() && J.Str("state") == "open", !No.empty() ? No : J.Str("why"), J.Str("link") });
		});
	}
	/** The recording itself, once it is here. */
	Tape Get(int Id) const { return Has(Id) ? Wishes[static_cast<size_t>(Id)].Got : nullptr; }
	/** Now: the made sound if it is here, or else the stand-in, a sound of the engine. 0 = neither. */
	Handle Play(int Id, const How& H = {}, int Instead = -1) { const Tape T = Get(Id); return T ? Sound.Play(T, H) : Sound.Play(Instead, H); }

	// ================================================================ songs and playlists
	/** Then is told what was found, or why nothing could be. */
	void FindSongs(const std::string& Words, std::function<void(const std::vector<Song>&, const std::string&)> Then)
	{
		Ask({ "GET", "/v1/songs?find=" + InPath(Words), {} }, false, 0, [Then = std::move(Then)](int Code, const Json& J, Tape) { Then(ReadSongs(J["songs"]), Trouble(Code, J)); });
	}
	/** The playlists there are; their songs come with Open. */
	void FindPlaylists(const std::string& Words, std::function<void(const std::vector<Playlist>&, const std::string&)> Then)
	{
		Ask({ "GET", "/v1/playlists?find=" + InPath(Words), {} }, false, 0, [Then = std::move(Then)](int Code, const Json& J, Tape)
		{
			std::vector<Playlist> Out; for (const Json& P : J["playlists"].Items) { if (Proper(P.Str("id"))) { Out.push_back(ReadPlaylist(P)); } }
			Then(Out, Trouble(Code, J));
		});
	}
	void Open(const std::string& PlaylistId, std::function<void(const Playlist&, const std::string&)> Then)
	{
		if (!Proper(PlaylistId)) { Then({}, "that isn't the id of a playlist"); return; }
		Ask({ "GET", "/v1/playlists/" + PlaylistId, {} }, false, 0, [Then = std::move(Then)](int Code, const Json& J, Tape) { Then(ReadPlaylist(J), Trouble(Code, J)); });
	}
	/** Fetches a song. It is kept for as long as somebody holds the Tape, and no longer. */
	void Load(const Song& S, std::function<void(Tape, const std::string&)> Then)
	{
		if (!Proper(S.Id)) { Then(nullptr, "that isn't the id of a song"); return; }
		Ask({ "GET", "/v1/songs/" + S.Id + "/audio", {} }, true, 0, [Then = std::move(Then)](int Code, const Json& J, Tape T) { Then(T, T ? std::string() : Trouble(Code, J, "not a sound this game can read")); });
	}

private:
	using After = std::function<void(int Code, const Json&, Tape)>;
	struct Call { Request R; bool bSound = false, bTrim = false; After Then; uint64_t Sent = 0; int Tries = 0; float Wait = 0.f, Age = 0.f; };
	struct Letter { uint64_t Sent = 0; int Code = 0; Json J; Tape T; };
	struct Box { std::mutex Lock; std::vector<Letter> In; };      // outlives the Cloud when an answer is still under way
	struct Made { Wish Want; State Now = State::None; std::string Id, Why, Link; Tape Got; float Age = 0.f, NextLook = 0.f; };

	bool Has(int Id) const { return Id >= 0 && Id < static_cast<int>(Wishes.size()); }
	static bool Same(const Wish& A, const Wish& B) { return A.Kind == B.Kind && A.Variant == B.Variant && A.Seconds == B.Seconds && A.Text == B.Text && A.Lyrics == B.Lyrics; }
	/** An id goes into an address, so it is letters, digits, - and _ only. */
	static bool Proper(const std::string& Id) { return !Id.empty() && Id.size() <= 80 && Id.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_") == std::string::npos; }
	static std::string InPath(const std::string& S)
	{
		std::string Out;
		for (const char C : S)
		{
			if ((C >= 'a' && C <= 'z') || (C >= 'A' && C <= 'Z') || (C >= '0' && C <= '9')) { Out += C; }
			else { const char* Hex = "0123456789ABCDEF"; Out += '%'; Out += Hex[(C >> 4) & 15]; Out += Hex[C & 15]; }
		}
		return Out;
	}
	static std::string Trouble(int Code, const Json& J, const char* Else = nullptr)
	{
		if (Code == 200 && J.Kind == Json::Is::Table) { return {}; }
		const std::string Said = J.Str("message");
		return !Said.empty() ? Said : Code == 0 ? "no answer from the relay" : Code == 200 ? (Else ? Else : "the relay's answer makes no sense") : "the relay answered " + std::to_string(Code);
	}
	static Song ReadSong(const Json& J) { return { J.Str("id"), J.Str("title"), J.Str("by"), J.Str("licence"), J.Str("link"), static_cast<float>(J.Num("seconds")) }; }
	static std::vector<Song> ReadSongs(const Json& J) { std::vector<Song> Out; for (const Json& S : J.Items) { if (Proper(S.Str("id"))) { Out.push_back(ReadSong(S)); } } return Out; }
	static Playlist ReadPlaylist(const Json& J) { return { J.Str("id"), J.Str("title"), J.Str("by"), ReadSongs(J["songs"]) }; }

	void Ask(Request R, bool bSound, bool bTrim, After Then) { Call C; C.R = std::move(R); C.bSound = bSound; C.bTrim = bTrim; C.Then = std::move(Then); Calls.push_back(std::move(C)); }
	void Send()
	{
		int Out = 0; for (const Call& C : Calls) { Out += C.Sent != 0; }
		std::vector<std::pair<Request, Answer>> Go;      // sent at the end: a Fetch that answers at once must not find us half way
		for (Call& C : Calls)
		{
			if (Out >= MostAtOnce) { break; }
			if (C.Sent != 0 || C.Wait > 0.f) { continue; }
			C.Sent = ++LastSent; C.Age = 0.f; ++C.Tries; ++Out;
			Go.emplace_back(C.R, [To = Mail, Sent = C.Sent, bSound = C.bSound, bTrim = C.bTrim, More = Decode](Reply A)
			{
				Letter L; L.Sent = Sent; L.Code = A.Code;
				if (bSound && A.Code == 200)
				{
					base::Clip C;
					if (ReadWav(A.Body.data(), A.Body.size(), C) || (More && More(A.Body.data(), A.Body.size(), C) && C.Frames() > 1)) { if (bTrim) { TrimStart(C); } L.T = std::make_shared<const base::Clip>(std::move(C)); }
				}
				else if (A.Body.size() < (4u << 20)) { Json::Read(reinterpret_cast<const char*>(A.Body.data()), A.Body.size(), L.J); }
				std::lock_guard<std::mutex> Hold(To->Lock); To->In.push_back(std::move(L));
			});
		}
		for (auto& [R, Then] : Go) { if (Net) { Net(R, Then); } else { Then({}); } }
	}
	void Arrived(Letter& L)
	{
		for (size_t I = 0; I < Calls.size(); ++I)
		{
			Call& C = Calls[I];
			if (C.Sent != L.Sent) { continue; }
			// Busy, or away for a moment: once more, each time after a longer wait.
			if ((L.Code == 0 || L.Code == 429 || L.Code == 502 || L.Code == 503 || L.Code == 504) && C.Tries < MostTries) { C.Sent = 0; C.Wait = static_cast<float>(1 << C.Tries); return; }
			const After Then = std::move(C.Then);
			Calls.erase(Calls.begin() + static_cast<std::ptrdiff_t>(I));
			Then(L.Code, L.J, L.T);
			return;
		}
	}
	static void Fail(Made& W, std::string Why) { W.Now = State::Failed; W.Why = std::move(Why); }
	void Query(size_t I, Request R)
	{
		Wishes[I].NextLook = 0.f;
		Ask(std::move(R), false, false, [this, I](int Code, const Json& J, Tape)
		{
			Made& W = Wishes[I];
			if (W.Now != State::Waiting) { return; }
			const std::string Id = J.Str("id"), Now = J.Str("state"), No = Trouble(Code, J);
			if (!No.empty()) { Fail(W, No); if (const std::string E = J.Str("error"); E == "NeedsKey" || E == "NeedsPlan") { W.Now = State::Locked; W.Link = J.Str("link"); } return; }
			if (Now == "failed") { Fail(W, J.Str("why").empty() ? "it could not be made" : J.Str("why")); return; }
			if (!Proper(Id)) { Fail(W, "the relay's answer makes no sense"); return; }
			W.Id = Id;
			if (Now != "ready") { W.NextLook = LookEvery; return; }
			Ask({ "GET", "/v1/audio/" + Id, {} }, true, W.Want.Kind == What::Effect, [this, I](int Got, const Json& Said, Tape T)
			{
				Made& To = Wishes[I];
				if (To.Now != State::Waiting) { return; }
				if (T) { To.Got = std::move(T); To.Now = State::Ready; } else { Fail(To, Trouble(Got, Said, "not a sound this game can read")); }
			});
		});
	}

	Engine& Sound; Fetch Net; Decoder Decode;
	std::shared_ptr<Box> Mail;
	std::deque<Made> Wishes; std::deque<Call> Calls;
	uint64_t LastSent = 0;
};

/** Plays songs one after another, each fading into the next: a radio, a jukebox, the music of a level. */
class Radio
{
public:
	Radio(Cloud& InNet, Engine& InSound) : Net(InNet), Sound(InSound) {}
	Radio(const Radio&) = delete;
	Radio& operator=(const Radio&) = delete;
	float FadeSec = 2.f;

	/** From the first song on, and round again. Placed (H.bPlaced), it stands in the world: a shop, a car driving by.
	    Shuffle: any number but 0 mixes the songs, each number in its own way. */
	void Play(std::vector<Song> S, const How& H = { .On = Bus::Music }, uint32_t Shuffle = 0)
	{
		Stop(FadeSec);
		List = std::move(S); Way = H; Way.bLoop = false; At = 0; Misses = 0; Rest = 0.f;
		if (Shuffle != 0) { base::Noise Dice; Dice.S = Shuffle; for (int I = 0; I < 8; ++I) { Dice.Next(); } for (size_t I = List.size(); I > 1; --I) { std::swap(List[I - 1], List[static_cast<size_t>(Dice.Unit() * static_cast<float>(I)) % I]); } }
		bOn = !List.empty();
	}
	void Stop(float Fade = 1.f) { Sound.Stop(Current, Fade); Current = 0; Tuned.reset(); Ready = nullptr; bOn = bAsked = bSkip = false; NowOn = Song(); }
	/** The next song, as soon as it is here. */
	void Next() { bSkip = bOn; }
	/** Switched on, whether a song is here yet or not. */
	bool IsOn() const { return bOn; }
	/** A song is being heard. */
	bool IsPlaying() const { return Current != 0 && Sound.IsPlaying(Current); }
	/** What is on. Show the title and By to your players. */
	const Song& Now() const { return NowOn; }
	/** Why the last song that was missed was missed. */
	const std::string& Why() const { return Reason; }
	void Move(const Vec& To, const Vec& Vel = {}) { Way.At = To; Way.Vel = Vel; Sound.Move(Current, To, Vel); }

	/** Once a frame. */
	void Tick(float Dt)
	{
		if (!bOn) { return; }
		Rest = std::max(0.f, Rest - base::Finite(Dt, 0.f, 10.f));
		if (!Ready && !bAsked && Rest <= 0.f)
		{
			bAsked = true; Tuned = std::make_shared<int>(0);
			Coming = List[At]; At = (At + 1) % List.size();
			Net.Load(Coming, [this, Mine = std::weak_ptr<int>(Tuned)](Tape T, const std::string& No)
			{
				if (Mine.expired()) { return; }      // switched off meanwhile, or gone
				bAsked = false; Ready = std::move(T);
				if (Ready) { Misses = 0; } else { Reason = No; if (++Misses >= List.size()) { Misses = 0; Rest = 60.f; } }      // none of them: leave it alone for a while
			});
		}
		const bool bOver = !IsPlaying();
		if (bOver) { Current = 0; NowOn = Song(); }
		if (Ready && (bOver || bSkip || Sound.FramesDone() >= FadeAt))
		{
			const double Long = static_cast<double>(Ready->Frames()) / Ready->Rate / std::max(0.05f, Way.Pitch);
			const float Fade = std::min(base::Finite(FadeSec, 0.f, 20.f), static_cast<float>(Long / 4.0));
			How H = Way; H.FadeInSec = bOver ? 0.f : Fade;
			if (const Handle New = Sound.Play(Ready, H))
			{
				Sound.Stop(Current, Fade);
				Current = New; NowOn = Coming; FadeAt = Sound.FramesDone() + static_cast<uint64_t>((Long - Fade) * Sound.GetRate());
				Ready = nullptr; bSkip = false;
			}
		}
	}

private:
	Cloud& Net; Engine& Sound;
	std::vector<Song> List; How Way; size_t At = 0, Misses = 0;
	Handle Current = 0; Tape Ready; Song Coming, NowOn; std::shared_ptr<int> Tuned; std::string Reason;
	uint64_t FadeAt = 0; float Rest = 0.f; bool bOn = false, bAsked = false, bSkip = false;
};
} // namespace soundverse::cloud
