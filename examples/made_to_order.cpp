// Sounds made to order, and a playlist, through the engine and a relay on this computer. In one window:
//   python3 -I tools/relay.py --pretend                       beeps, without a key and without money. Add --songs songs.json for a playlist
// and in another (Mac or Linux):
//   clang++ -std=c++20 -O2 -pthread -I Source/SoundverseAudio/Public examples/made_to_order.cpp -o /tmp/made_to_order
//   /tmp/made_to_order [folder to write to] [port]
// It slams a door at once with a stand-in, then again with the made sound, puts the first playlist on, and writes it all to made_to_order.wav.
#include "soundverse/cloud.h"
#include "soundverse/wav.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <thread>

#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>

namespace sv = soundverse;

/** The shortest way to reach a relay on this computer. A real game uses the network library it has, and https. */
static sv::cloud::Reply Ask(int Port, const sv::cloud::Request& R)
{
	sv::cloud::Reply Out;
	const int S = ::socket(AF_INET, SOCK_STREAM, 0); if (S < 0) { return Out; }
	sockaddr_in To {}; To.sin_family = AF_INET; To.sin_port = htons(static_cast<uint16_t>(Port)); To.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	const std::string Q = R.Method + " " + R.Path + " HTTP/1.0\r\nHost: localhost\r\nContent-Length: " + std::to_string(R.Body.size()) + "\r\n\r\n" + R.Body;
	std::string In;
	if (::connect(S, reinterpret_cast<const sockaddr*>(&To), sizeof(To)) == 0 && ::send(S, Q.data(), Q.size(), 0) == static_cast<ssize_t>(Q.size()))
	{
		char Part[65536]; for (ssize_t N; (N = ::recv(S, Part, sizeof(Part), 0)) > 0; ) { In.append(Part, static_cast<size_t>(N)); }
	}
	::close(S);
	const size_t Head = In.find("\r\n\r\n");
	if (Head != std::string::npos && In.compare(0, 5, "HTTP/") == 0) { Out.Code = std::atoi(In.c_str() + 9); Out.Body.assign(In.begin() + static_cast<std::ptrdiff_t>(Head) + 4, In.end()); }
	return Out;
}

int main(int Count, char** Arg)
{
	const std::string To = Count > 1 ? std::string(Arg[1]) + "/" : "";
	const int Port = Count > 2 ? std::atoi(Arg[2]) : 8787;
	constexpr int Rate = 48000, Frame = Rate / 60;
	std::vector<std::thread> Threads; std::vector<float> Out;
	bool bDoor = false, bSongs = false;
	{
		sv::Engine Sound(static_cast<float>(Rate));
		sv::cloud::Cloud Net(Sound, [&](const sv::cloud::Request& R, sv::cloud::Answer Then) { Threads.emplace_back([Port, R, Then] { Then(Ask(Port, R)); }); });
		sv::cloud::Radio Radio(Net, Sound);
		const auto Play = [&](float Seconds) { for (int I = 0; I < static_cast<int>(Seconds * 60.f); ++I) { Net.Tick(1.f / 60.f); Radio.Tick(1.f / 60.f); Sound.Tick(); Out.resize(Out.size() + 2 * Frame); Sound.Render(&Out[Out.size() - 2 * Frame], Frame); } };

		const sv::How AtTheDoor { .bPlaced = true, .At = { 3, -1, 0 } };
		const int Door = Net.Make({ .Text = "a heavy wooden door slams shut", .Seconds = 2.f });      // a real game asks while it loads
		Net.Play(Door, AtTheDoor, Sound.Named("Crash"));      // the door slams now: the stand-in
		Play(1.f);
		std::printf("asked for a door\n");
		for (int I = 0; I < 6000 && Net.Look(Door) == sv::cloud::State::Waiting; ++I) { Net.Tick(0.1f); std::this_thread::sleep_for(std::chrono::milliseconds(100)); }
		bDoor = Net.Look(Door) == sv::cloud::State::Ready;
		if (bDoor) { std::printf("the door is made\n"); Net.Play(Door, AtTheDoor, Sound.Named("Crash")); Play(3.f); } else { std::printf("no door: %s\n", Net.Why(Door).c_str()); }

		bool bTold = false;
		Net.FindPlaylists("", [&](const std::vector<sv::cloud::Playlist>& P, const std::string& Why)
		{
			if (P.empty()) { std::printf("no playlist: %s\n", Why.empty() ? "the relay has none" : Why.c_str()); bTold = true; return; }
			Net.Open(P[0].Id, [&](const sv::cloud::Playlist& L, const std::string&) { std::printf("on the radio: %s\n", L.Title.c_str()); Radio.Play(L.Songs, { .On = sv::Bus::Music, .bPlaced = true, .At = { 4, 3, 0 } }); bTold = true; });
		});
		for (int I = 0; I < 200 && !(bTold && (!Radio.IsOn() || Radio.IsPlaying())); ++I) { Net.Tick(0.05f); Radio.Tick(0.f); Sound.Tick(); std::this_thread::sleep_for(std::chrono::milliseconds(50)); }
		if (Radio.IsPlaying()) { bSongs = true; const sv::cloud::Song S = Radio.Now(); std::printf("%s, by %s (%s)\n", S.Title.c_str(), S.By.c_str(), S.Licence.c_str()); Play(20.f); }
	}
	for (std::thread& T : Threads) { T.join(); }
	const std::vector<uint8_t> W = sv::WriteWav(Out.data(), static_cast<int>(Out.size() / 2), 2, Rate);
	FILE* F = std::fopen((To + "made_to_order.wav").c_str(), "wb"); if (!F) { std::printf("cannot write there\n"); return 1; }
	const bool bAll = std::fwrite(W.data(), 1, W.size(), F) == W.size(); std::fclose(F);
	std::printf("%smade_to_order.wav, %s door, %s\n", To.c_str(), bDoor ? "a made" : "no made", bSongs ? "with songs" : "without songs");
	return bAll && bDoor ? 0 : 1;
}
