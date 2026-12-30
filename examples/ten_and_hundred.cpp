// Everything that is free, one after the other: the ten instruments play a phrase each, then the hundred sound effects. Writes ten_and_hundred.wav.
//   c++ -std=c++20 -O2 -I Source/SoundverseAudio/Public examples/ten_and_hundred.cpp -o /tmp/ten_and_hundred && /tmp/ten_and_hundred [folder to write to]
#include "soundverse/engine.h"
#include "soundverse/sounds.h"
#include "soundverse/wav.h"
#include <cstdio>
#include <string>

namespace sv = soundverse;

int main(int Count, char** Arg)
{
	constexpr int Rate = 48000, Frame = Rate / 60;
	sv::Engine Sound(static_cast<float>(Rate)); std::vector<float> Out;
	const auto Play = [&](float Seconds) { for (int I = 0; I < static_cast<int>(Seconds * 60.f); ++I) { Sound.Tick(); Out.resize(Out.size() + 2 * Frame); Sound.Render(&Out[Out.size() - 2 * Frame], Frame); } };

	const int Me = Sound.OpenPlayer();
	for (int W = 0; W < sv::play::WhatCount; ++W)
	{
		sv::play::Setup S; S.Kind = static_cast<sv::play::What>(W); Sound.SetPlayer(Me, S);
		const sv::play::Row& Is = sv::play::RowOf(S.Kind); const bool bDrums = Is.M == sv::play::Model::Skin;
		const int Notes[] = { 0, 4, 7, 12 };      // a tabla and a drum kit have strokes where the others have notes
		for (int I = 0; I < 4; ++I) { Sound.Press(Me, 0, bDrums ? I : Is.Home + Notes[I], 0.75f); Play(0.4f); Sound.Release(Me, 0); Play(0.05f); }
		Play(0.8f);
	}
	Sound.ClosePlayer(Me);
	for (const sv::sounds::About& One : sv::sounds::All) { const sv::Handle H = Sound.Play(Sound.Named(One.Name)); Play(One.Sec > 0.f ? One.Sec : 1.5f); Sound.Stop(H); Play(0.2f); }      // those without an end get a second and a half
	std::printf("%s\n", sv::Engine::Why("Dragon"));      // what any other name gets

	const std::vector<uint8_t> W = sv::WriteWav(Out.data(), static_cast<int>(Out.size() / 2), 2, Rate);
	const std::string To = (Count > 1 ? std::string(Arg[1]) + "/" : std::string()) + "ten_and_hundred.wav";
	FILE* F = std::fopen(To.c_str(), "wb"); if (!F) { std::printf("cannot write there\n"); return 1; }
	const bool bAll = std::fwrite(W.data(), 1, W.size(), F) == W.size(); std::fclose(F);
	std::printf("%s, %.0f seconds\n", To.c_str(), static_cast<double>(Out.size() / 2) / Rate); return bAll ? 0 : 1;
}
