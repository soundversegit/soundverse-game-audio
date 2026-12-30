// Measures the ten instruments and the hundred free sounds. c++ -std=c++20 -O2 -I Source/SoundverseAudio/Public tests/test_free.cpp
#include "soundverse/cloud.h"
#include <cstdio>
using namespace soundverse;
static int Bad = 0, Good = 0;
static void Check(bool b, const char* What, double Got) { (b ? Good : Bad)++; std::printf("%s %s: %.4g\n", b ? "ok  " : "BAD ", What, Got); }
static std::vector<float> Take(Engine& E, float Sec) { std::vector<float> O(static_cast<size_t>(Sec * 48000.f) * 2); for (size_t I = 0; I + 1024 <= O.size(); I += 1024) { E.Render(&O[I], 512); E.Tick(); } return O; }
static double Rms(const std::vector<float>& V, size_t A, size_t B) { double S = 0; for (size_t I = A; I < B; ++I) { S += V[I] * V[I]; } return std::sqrt(S / static_cast<double>(B - A)); }
/** Pitch by comparing the sound with itself a little later. */
static double Hz(const std::vector<float>& V, size_t From, double Want)
{
	const int N = 12000; double Best = -1, At = 0; std::vector<double> C(static_cast<size_t>(48000 / Want * 1.2) + 3);
	const int Lo = static_cast<int>(48000 / Want * 0.85), Hi = static_cast<int>(48000 / Want * 1.15) + 1;
	for (int L = Lo - 1; L <= Hi + 1 && L < static_cast<int>(C.size()); ++L) { double S = 0, E = 1e-12; for (int I = 0; I < N; ++I) { const double X = V[2 * (From + I)], Y = V[2 * (From + I + L)]; S += X * Y; E += Y * Y; } C[L] = S / std::sqrt(E); }
	for (int L = Lo; L <= Hi && L + 1 < static_cast<int>(C.size()); ++L) { if (C[L] > Best) { Best = C[L]; At = L + 0.5 * (C[L - 1] - C[L + 1]) / (C[L - 1] - 2 * C[L] + C[L + 1]); } }
	return 48000 / At;
}
/** How much it is like itself half a turn later, beside a whole turn: near 1 = it sounds an octave too high. */
static double Octave(const std::vector<float>& V, size_t From, double Want)
{
	const auto Like = [&](double Lag) { double S = 0, A = 1e-12, B = 1e-12; const size_t L = static_cast<size_t>(Lag + 0.5); for (size_t I = 0; I < 12000; ++I) { const double X = V[2 * (From + I)], Y = V[2 * (From + I + L)]; S += X * Y; A += X * X; B += Y * Y; } return S / std::sqrt(A * B); };
	return Like(24000 / Want) / Like(48000 / Want);
}
int main()
{
	const struct { play::What W; int Midi; const char* Name; } Tuned[] = { { play::What::Guitar, 52, "guitar" }, { play::What::Piano, 60, "piano" }, { play::What::Violin, 69, "violin" }, { play::What::Bansuri, 69, "bansuri" },
		{ play::What::ElectricGuitar, 52, "electric guitar" }, { play::What::Bass, 40, "bass guitar" }, { play::What::Saxophone, 60, "saxophone" }, { play::What::Saxophone, 74, "saxophone, high" }, { play::What::Synth, 60, "synth" } };
	Check(play::WhatCount == 10, "instruments", play::WhatCount);
	for (const auto& X : Tuned)
	{
		Engine E(48000.f); const int Me = E.OpenPlayer(); play::Setup S; S.Kind = X.W; E.SetPlayer(Me, S); E.Press(Me, 0, X.Midi, 0.8f);
		const auto V = Take(E, 1.2f); const double Want = play::HzOf(static_cast<float>(X.Midi)), Cents = 1200 * std::log2(Hz(V, 24000, Want) / Want);
		std::printf("%s\n", X.Name); Check(std::fabs(Cents) < 25, "  cents off", Cents); Check(Octave(V, 24000, Want) < 0.9, "  not an octave high", Octave(V, 24000, Want)); Check(Rms(V, 24000, 72000) > 0.003, "  loudness", Rms(V, 24000, 72000));
		E.Release(Me, 0); Take(E, 2.f); const auto Q = Take(E, 0.5f); Check(Rms(Q, 0, Q.size()) < 0.003, "  silent after letting go", Rms(Q, 0, Q.size()));
	}
	for (const play::What W : { play::What::Tabla, play::What::Drums })
	{
		Engine E(48000.f); const int Me = E.OpenPlayer(); play::Setup S; S.Kind = W; E.SetPlayer(Me, S);
		for (int P = 0; P < play::Pads; ++P) { E.Press(Me, static_cast<uint8_t>(P), P, 0.8f); const auto V = Take(E, 0.3f); Check(Rms(V, 0, 14400) > 0.002, play::PadsOf(W)[P].Name, Rms(V, 0, 14400)); Take(E, 1.5f); }
	}
	for (int I = 0; I < sounds::Count; ++I)
	{
		Engine E(48000.f); const Handle H = E.Play(Engine::Named(sounds::Names[I])); const auto V = Take(E, 6.f); float Top = 0; for (float X : V) { Top = std::isfinite(X) ? std::max(Top, std::fabs(X)) : 99.f; }
		std::printf("%s\n", sounds::Names[I]); Check(Top > 0.02f && Top <= 1.f, "  peak", Top); Check(Rms(V, 0, 96000) > 0.002, "  loudness", Rms(V, 0, 96000));
		const bool bShort = sounds::Ends(static_cast<sounds::Kind>(I)); Check(Engine::Named(sounds::Names[I]) == I, "  has its own name", I); Check(E.IsPlaying(H) == !bShort, bShort ? "  ends by itself" : "  goes on", E.IsPlaying(H));
		E.Stop(H); Take(E, 0.2f); Check(!E.IsPlaying(H), "  stops", E.IsPlaying(H));
	}
	Check(sounds::Count == 100 && Engine::Named("Dragon") == -1 && std::strstr(Engine::Why("Dragon"), "needs a Soundverse API key") && !*Engine::Why("Rain"), "a hundred sounds, and words for the next", sounds::Count);
	{
		// Locked, and then somebody pays: the same wish works.
		Engine E(48000.f); bool bPaid = false;
		const auto Say = [](int Code, const std::string& B) { return cloud::Reply{ Code, std::vector<uint8_t>(B.begin(), B.end()) }; };
		cloud::Cloud Net(E, [&](const cloud::Request& R, cloud::Answer Then)
		{
			const std::string Link = "\"link\":\"https://platform.soundverse.ai/enterprise-platform/plans\"";
			if (R.Path == "/v1/unlock") { Then(Say(200, bPaid ? "{\"state\":\"open\"}" : "{\"state\":\"locked\",\"error\":\"NeedsPlan\",\"why\":\"needs a monthly plan\"," + Link + "}")); }
			else { Then(bPaid ? Say(200, "{\"id\":\"a1\",\"state\":\"waiting\"}") : Say(402, "{\"error\":\"NeedsPlan\",\"message\":\"needs a monthly plan\"," + Link + "}")); }
		});
		const auto Wait = [&] { for (int I = 0; I < 5; ++I) { Net.Tick(0.1f); } };
		cloud::Wish W; W.Text = "a door"; const int Id = Net.Make(W); Wait();
		Check(Net.Look(Id) == cloud::State::Locked && Net.Link(Id).find("/plans") != std::string::npos && !Net.Why(Id).empty(), "no plan: locked, with the link", static_cast<int>(Net.Look(Id)));
		cloud::Unlock U; Net.AskUnlock([&](const cloud::Unlock& X) { U = X; }); Wait(); Check(!U.bOpen && U.Link.find("/plans") != std::string::npos, "the game can ask first", U.bOpen);
		bPaid = true; Net.AskUnlock([&](const cloud::Unlock& X) { U = X; }); Wait(); Check(U.bOpen, "paid: open", U.bOpen);
		const int Again = Net.Make(W); Wait(); Check(Net.Look(Again) == cloud::State::Waiting, "and the same wish is made now", static_cast<int>(Net.Look(Again)));
	}
	std::printf("%d good, %d bad\n", Good, Bad); return Bad ? 1 : 0;
}
