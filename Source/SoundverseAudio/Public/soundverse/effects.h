// effects.h      the names of the hundred free sound effects, and ninety of them, worked out sample by sample like the first ten
//                (sounds.h). Nothing is recorded: a drop is a small sine that slides up, a bell is a handful of swings that die
//                away at their own pace, a shot is a crack, a body and an echo. Two footsteps are never the same.
#pragma once

#include "base.h"

namespace soundverse::sounds
{
/** The order is saved and sent over the network: new ones go at the end. */
enum class Kind : uint8_t
{
	Rain, Wind, Waves, Crickets, Crowd, Engine, Train, Helicopter, Horn, Crash,
	// these go on until you stop them
	HeavyRain, Storm, River, Waterfall, Drips, Bubbles, Fire, Leaves, Earthquake, Birds, Frogs, Bees,
	Motorbike, Truck, RaceCar, Jet, Rocket, Spaceship, ForceField, Siren, Alarm, Drill, Saw, Electricity, Static, Clock,
	Heartbeat, Applause, Typing, Gallop, MachineGun,
	// these end by themselves
	Thunder, Dog, Cat, Cow, Rooster, Wolf, Owl, Snake,
	Footstep, FootstepGrass, FootstepGravel, FootstepSnow, FootstepWood, FootstepMetal, FootstepWater, Jump, Whoosh, Splash,
	Pistol, Rifle, Shotgun, Cannon, Explosion, Laser, Ricochet, Reload, SwordSwing, SwordHit, Punch, Arrow,
	DoorCreak, DoorSlam, Knock, Doorbell, GlassBreak, WoodBreak, MetalHit, Chain, CameraShutter, ChurchBell, BikeBell, Whistle, Firework, TireScreech, ShipHorn,
	Click, Confirm, Error, Notification, Coin, PowerUp, PowerDown, LevelUp, GameOver, Countdown, Heal, MagicSpell, Teleport, Freeze,
	Count
};
constexpr int Count = static_cast<int>(Kind::Count);

struct About { const char* Name; float Sec; float Level; };      // Sec: how long it lasts, 0 = until you stop it. Level: measured, so that all are about as loud as they should be beside each other

inline constexpr About All[Count] = {
	{ "Rain", 0.f, 1.f }, { "Wind", 0.f, 1.f }, { "Waves", 0.f, 1.f }, { "Crickets", 0.f, 1.f }, { "Crowd", 0.f, 1.f }, { "Engine", 0.f, 1.f }, { "Train", 0.f, 1.f }, { "Helicopter", 0.f, 1.f }, { "Horn", 0.72f, 1.f }, { "Crash", 1.6f, 1.f },
	{ "HeavyRain", 0.f, 0.742f }, { "Storm", 0.f, 0.477f }, { "River", 0.f, 1.07f }, { "Waterfall", 0.f, 0.929f }, { "Drips", 0.f, 0.722f }, { "Bubbles", 0.f, 0.55f }, { "Fire", 0.f, 0.764f }, { "Leaves", 0.f, 0.694f }, { "Earthquake", 0.f, 1.16f }, { "Birds", 0.f, 0.404f }, { "Frogs", 0.f, 0.702f }, { "Bees", 0.f, 0.513f },
	{ "Motorbike", 0.f, 0.511f }, { "Truck", 0.f, 0.508f }, { "RaceCar", 0.f, 0.533f }, { "Jet", 0.f, 1.03f }, { "Rocket", 0.f, 0.718f }, { "Spaceship", 0.f, 0.251f }, { "ForceField", 0.f, 0.295f }, { "Siren", 0.f, 0.25f }, { "Alarm", 0.f, 0.491f }, { "Drill", 0.f, 0.412f }, { "Saw", 0.f, 0.681f }, { "Electricity", 0.f, 0.384f }, { "Static", 0.f, 0.524f }, { "Clock", 0.f, 0.844f },
	{ "Heartbeat", 0.f, 0.75f }, { "Applause", 0.f, 0.843f }, { "Typing", 0.f, 0.801f }, { "Gallop", 0.f, 0.726f }, { "MachineGun", 0.f, 0.602f },
	{ "Thunder", 5.5f, 0.804f }, { "Dog", 0.75f, 0.392f }, { "Cat", 0.95f, 0.135f }, { "Cow", 2.0f, 0.302f }, { "Rooster", 2.1f, 0.306f }, { "Wolf", 3.5f, 0.369f }, { "Owl", 2.3f, 0.243f }, { "Snake", 1.5f, 0.394f },
	{ "Footstep", 0.35f, 0.96f }, { "FootstepGrass", 0.4f, 0.338f }, { "FootstepGravel", 0.45f, 0.399f }, { "FootstepSnow", 0.45f, 0.357f }, { "FootstepWood", 0.4f, 0.917f }, { "FootstepMetal", 0.6f, 0.881f }, { "FootstepWater", 0.6f, 0.791f }, { "Jump", 0.34f, 0.501f }, { "Whoosh", 0.55f, 0.595f }, { "Splash", 1.6f, 0.796f },
	{ "Pistol", 0.9f, 0.937f }, { "Rifle", 1.4f, 0.605f }, { "Shotgun", 1.3f, 0.56f }, { "Cannon", 2.8f, 0.461f }, { "Explosion", 3.4f, 0.387f }, { "Laser", 0.5f, 0.772f }, { "Ricochet", 1.0f, 0.613f }, { "Reload", 1.15f, 0.852f }, { "SwordSwing", 0.4f, 0.471f }, { "SwordHit", 1.4f, 0.698f }, { "Punch", 0.3f, 1.04f }, { "Arrow", 0.95f, 0.723f },
	{ "DoorCreak", 1.7f, 0.655f }, { "DoorSlam", 1.0f, 0.867f }, { "Knock", 0.95f, 1.24f }, { "Doorbell", 2.6f, 0.436f }, { "GlassBreak", 1.6f, 0.737f }, { "WoodBreak", 1.0f, 1.15f }, { "MetalHit", 1.9f, 0.524f }, { "Chain", 1.4f, 0.814f }, { "CameraShutter", 0.32f, 0.844f }, { "ChurchBell", 5.6f, 0.411f }, { "BikeBell", 1.6f, 0.339f }, { "Whistle", 0.85f, 0.388f }, { "Firework", 3.2f, 0.484f }, { "TireScreech", 1.6f, 0.391f }, { "ShipHorn", 3.4f, 0.529f },
	{ "Click", 0.07f, 0.732f }, { "Confirm", 0.55f, 0.617f }, { "Error", 0.5f, 0.49f }, { "Notification", 1.1f, 0.573f }, { "Coin", 0.6f, 0.718f }, { "PowerUp", 0.95f, 0.499f }, { "PowerDown", 0.95f, 0.533f }, { "LevelUp", 1.6f, 0.629f }, { "GameOver", 2.4f, 0.503f }, { "Countdown", 3.8f, 0.667f }, { "Heal", 1.6f, 0.601f }, { "MagicSpell", 1.9f, 0.758f }, { "Teleport", 1.3f, 0.559f }, { "Freeze", 1.5f, 0.759f },
};
/** True for a sound that ends by itself, false for one that goes on until you stop it. */
constexpr bool Ends(Kind K) { return All[static_cast<int>(K)].Sec > 0.f; }

/** One small thing that rings once and dies away: a drop, a splinter, one swing of a bell. It may slide while it does. */
struct Ping
{
	float P = 0.f, Step = 0.f, Slide = 1.f, E = 0.f, D = 0.f, Up = 0.f; int Wait = 0;
	void Set(float Hz, float OctavesPerSec, float T60, float Gain, float WaitSec, float Rate)
	{
		P = 0.f; Up = 0.f; Step = std::min(Hz, 0.42f * Rate) / Rate; Slide = std::exp2(OctavesPerSec / Rate); E = Gain;
		D = std::exp(-6.9078f / (std::max(T60, 0.002f) * Rate)); Wait = static_cast<int>(WaitSec * Rate);
	}
	float Go()
	{
		if (E < 0.00002f) { return 0.f; }
		if (Wait > 0) { --Wait; return 0.f; }
		P += Step; if (P >= 1.f) { P -= 1.f; }
		Step = std::min(Step * Slide, 0.45f); E *= D; Up += 0.07f * (1.f - Up);      // it swells within a third of a millisecond, so it never clicks
		return E * Up * std::sin(base::Tau * P);
	}
};

/** One of the ninety, sounding. One channel. Nothing is allocated after it is made. */
class Made
{
public:
	void Start(Kind InKind, float InPitch, uint32_t Seed)
	{
		K = InKind; N.S = Seed ? Seed : 1u; for (int I = 0; I < 4; ++I) { N.Next(); }
		const bool bTuned = K >= Kind::Click || K == Kind::Doorbell || K == Kind::ChurchBell || K == Kind::BikeBell || K == Kind::Clock;
		F = InPitch * (bTuned ? 1.f : 1.f + 0.035f * N.Next());
	}
	bool Done() const { return Ends(K) && T > Mine().Sec; }
	void Render(float* Out, int Frames, float InRate)
	{
		Rate = InRate; Dt = 1.f / Rate; const float Sec = Mine().Sec, Level = Mine().Level;
		for (int I = 0; I < Frames; ++I)
		{
			const bool b = Left <= 0; if (b) { Left = base::Block; }
			--Left;
			if (Done()) { Out[I] = 0.f; continue; }
			float X = Go(b); bFresh = false;
			for (Ping& D : Pings) { X += D.Go(); }
			X *= Level * (Sec > 0.f ? std::min(1.f, (Sec - T) / (0.12f * Sec)) : 1.f);
			const float Abs = std::fabs(X); Out[I] = Abs > 0.7f ? std::copysign(0.7f + 0.3f * std::tanh((Abs - 0.7f) / 0.3f), X) : X;      // it leans on the ceiling instead of hitting it
			Last = T; if (Sec > 0.f || T < 60.f) { T += Dt; }
		}
	}

private:
	struct At { float T, V; };
	struct Note { float At, Hz, Sec, Gain; };
	/** A line through a few points: how a pitch, a mouth or a loudness moves. */
	template <int M> static float Path(const At (&W)[M], float X)
	{
		if (X <= W[0].T) { return W[0].V; }
		for (int I = 1; I < M; ++I) { if (X < W[I].T) { return W[I - 1].V + (W[I].V - W[I - 1].V) * (X - W[I - 1].T) / (W[I].T - W[I - 1].T); } }
		return W[M - 1].V;
	}
	const About& Mine() const { return All[static_cast<int>(K)]; }
	/** Loudness of something that begins at From, is at its loudest Rise later and falls to a third in Fall. */
	float Hit(float From, float Rise, float Fall) const { const float X = T - From; return X <= 0.f ? 0.f : std::min(1.f, X / Rise) * std::exp(-X / Fall); }
	float Rand(float Lo, float Hi) { return Lo + (Hi - Lo) * N.Unit(); }
	bool Chance(float PerSec) { return N.Unit() < PerSec * Dt; }
	bool Every(int I, float Lo, float Hi) { Due[I] -= Dt; if (Due[I] > 0.f) { return false; } Due[I] += Rand(Lo, Hi); return true; }
	/** True once, when that moment comes. */
	bool Now(float When) const { return T >= When && Last < When; }
	/** Something that wanders between 0 and 1: once a block. */
	float Drift(int I, float PerSec, float Speed)
	{
		const float Sec = base::Block * Dt;
		if (bFresh) { Is[I] = To[I] = N.Unit(); } else if (N.Unit() < Sec * PerSec) { To[I] = N.Unit(); }
		return Is[I] += (To[I] - Is[I]) * std::min(1.f, Sec * Speed);
	}
	/** Falls to a third in Sec: once a sample. */
	float Fade(float& V, float Sec) const { V *= 1.f - std::min(1.f, Dt / Sec); return V; }
	/** In braces, because C++ draws the random numbers there from left to right with every compiler; between plain brackets it may not. */
	struct Falls { float Hz, Slide, T60, Gain, Wait = 0.f; };
	void Drop(const Falls& W)
	{
		Ping* Best = &Pings[0]; for (Ping& D : Pings) { if (D.E < Best->E) { Best = &D; } }
		Best->Set(W.Hz * F, W.Slide, W.T60, W.Gain, W.Wait, Rate);
	}
	float Buzz(int I, float Hz) { P[I].Go(Hz, Rate); return base::Saw(P[I].P, Hz * Dt); }
	float Square(int I, float Hz) { P[I].Go(Hz, Rate); const float Q = P[I].P + 0.5f; return 0.5f * (base::Saw(P[I].P, Hz * Dt) - base::Saw(Q >= 1.f ? Q - 1.f : Q, Hz * Dt)); }
	/** A throat: a buzz with breath in it, through the three hollows R[0..2] of a mouth. */
	float Throat(float Hz, float Breath, float G2, float G3) { const float X = A.Go(Buzz(0, Hz)) + Breath * N.Next(); return R[0].Go(X) + G2 * R[1].Go(X) + G3 * R[2].Go(X); }
	void Mouth(float F1, float F2, float F3) { R[0].Set(F1 * F, 5.f, Rate); R[1].Set(F2 * F, 8.f, Rate); R[2].Set(F3 * F, 9.f, Rate); }
	/** Pushes of the cylinders of a motor: Count of them share one turn, each a little different. */
	float Push(float TurnsHz, int Cylinders, float Steep, float Rough)
	{
		const float Before = std::floor(P[0].P * static_cast<float>(Cylinders)); P[0].Go(TurnsHz, Rate);
		const float Q = P[0].P * static_cast<float>(Cylinders), Which = std::floor(Q), Part = Q - Which;
		if (Which != Before) { Beat = 1.f - Rough * N.Unit(); }
		return Beat * std::exp(-Steep * Part) * (1.f - std::exp(-90.f * Part));
	}
	/** Hard ground: a thud, a scrape and what rings in it. The heel comes first, then the toe. */
	float Step(float Thud, float NoiseHz, float Sharp, float Sec, float Grains, float RingHz, float RingSec, float RingGain)
	{
		if (bFresh)
		{
			E[0] = 1.f; Drop({ Thud, -2.f, 0.09f, 0.55f }); Drop({ Thud * 1.3f, -2.f, 0.05f, 0.2f, 0.095f }); R[0].Set(NoiseHz * F, Sharp, Rate); A.Set(120.f, Rate);
			if (RingGain > 0.f) { const float Of[5] = { 1.f, 2.16f, 2.77f, 4.21f, 5.93f }; for (int I = 0; I < 5; ++I) { Drop({ RingHz * Of[I] * Rand(0.96f, 1.04f), 0.f, RingSec / (1.f + 0.4f * I), RingGain / (1.f + 0.5f * I) }); if (I < 3) { Drop({ RingHz * Of[I] * 1.02f, 0.f, 0.6f * RingSec, 0.35f * RingGain, 0.095f }); } } }
		}
		if (Now(0.095f)) { E[0] += 0.55f; }
		Fade(E[0], Sec); float Loud = E[0];
		if (Grains > 0.f) { if (Chance(Grains)) { E[1] = N.Unit() * N.Unit() * 2.6f; } Loud *= Fade(E[1], 0.0022f) + 0.08f; }
		const float X = R[0].Go(N.Next() * Loud); return X - A.Go(X);
	}
	/** A shot or a blast: the crack, the body that gets duller, the thump you feel, and the echo from around. */
	float Shot(float When, float Crack, float CrackSec, float BodyHz, float BodySec, float Thump, float ThumpSec, float EchoHz, float EchoSec, float Echo, float Drive, bool b)
	{
		if (Now(When)) { Drop({ Thump * 1.6f, -1.f / ThumpSec, 1.6f * ThumpSec, 1.1f }); }
		if (T < When) { return 0.f; }
		if (b) { B.Set(BodyHz * F * (0.22f + 0.78f * std::exp(-(T - When) / (0.7f * BodySec))), Rate); S.Set(EchoHz * F * (0.35f + 0.65f * std::exp(-(T - When) / EchoSec)), Rate); Drift(0, 14.f, 20.f); }
		const float X = N.Next(), Y = N.Next();
		return std::tanh(Drive * (Crack * X * Hit(When, 0.0002f, CrackSec) + 1.7f * B.Go(X) * Hit(When, 0.0006f, BodySec) + 2.2f * Echo * S.Go(Y) * Hit(When + 0.012f, 0.03f, EchoSec) * (0.55f + 0.9f * Is[0])));
	}
	/** A few notes one after the other. Soft: like a small glass bar. Otherwise like an old game console. */
	template <int M> float Tune(const Note (&W)[M], bool bSoft, float TopHz)
	{
		for (const Note& X : W)
		{
			if (!Now(X.At)) { continue; }
			if (bSoft) { Drop({ X.Hz, 0.f, X.Sec, X.Gain }); Drop({ X.Hz * 2.003f, 0.f, 0.6f * X.Sec, 0.28f * X.Gain }); Drop({ X.Hz * 4.02f, 0.f, 0.25f * X.Sec, 0.16f * X.Gain }); }
			else { Hz0 = X.Hz * F; E[0] = X.Gain; E[1] = X.Sec; A.Set(TopHz, Rate); }
		}
		if (bSoft) { return 0.f; }
		Fade(E[0], 0.35f * E[1] + 0.0001f); E[2] += 0.02f * (E[0] - E[2]);
		return A.Go(Square(0, Hz0)) * E[2];
	}

	float Go(bool b)
	{
		switch (K)
		{
		// ------------------------------------------------------------------------------------ weather, water, nature
		case Kind::HeavyRain:
		{
			if (b) { A.Set(420.f, Rate); B.Set(7500.f, Rate); R[0].Set(1500.f * F, 9.f, Rate); R[1].Set(3100.f * F, 10.f, Rate); R[2].Set(5200.f * F, 8.f, Rate); Drift(0, 0.5f, 0.8f); }
			const float X = N.Next(), Up = Chance(1500.f) ? 3.f * N.Next() : 0.f, Tick = Up != 0.f ? Up * N.Unit() : 0.f, Sheet = B.Go(X) - 0.8f * A.Go(X);
			return Sheet * (0.42f + 0.12f * Is[0]) + 0.5f * A.Y + 0.35f * (R[0].Go(Tick) + R[1].Go(Tick) + R[2].Go(Tick));
		}
		case Kind::Storm:
		{
			if (bFresh) { Due[0] = 0.9f; }
			if (b) { A.Set(500.f, Rate); B.Set(7000.f, Rate); Drift(0, 0.6f, 0.9f); Drift(1, 9.f, 11.f); R[0].Set((190.f + 560.f * Is[0]) * F, 1.7f, Rate); R[1].Set(2300.f * F, 9.f, Rate); S.Set((90.f + 420.f * E[0] * E[0]) * F, Rate); }
			if (Every(0, 4.5f, 9.f)) { E[0] = 1.f; E[1] = 1.f; }
			Fade(E[0], 1.5f); Fade(E[1], 0.05f);
			const float X = N.Next(), Y = N.Next(), Tick = Chance(700.f) ? 3.f * Y : 0.f;
			return 0.24f * (B.Go(X) - 0.7f * A.Go(X)) + 0.14f * R[1].Go(Tick) + 0.42f * R[0].Go(Y) * (0.25f + 0.75f * Is[0]) + 1.2f * std::tanh(5.f * S.Go(X) * E[0] * (0.3f + 1.2f * Is[1])) + 0.35f * X * E[1];
		}
		case Kind::River:
		{
			if (b) { A.Set(380.f, Rate); B.Set(2100.f, Rate); Drift(0, 1.2f, 2.f); }
			if (Every(0, 0.006f, 0.034f)) { const float U = N.Unit(); Drop({ Rand(380.f, 1900.f), Rand(1.5f, 7.f), Rand(0.03f, 0.09f), 0.32f * U * U + 0.05f }); }
			const float X = N.Next(); return 0.42f * (B.Go(X) - A.Go(X)) * (0.7f + 0.4f * Is[0]) + 0.25f * A.Y;
		}
		case Kind::Waterfall:
		{
			if (b) { A.Set(260.f, Rate); B.Set(5200.f, Rate); S.Set(140.f, Rate); Drift(0, 0.8f, 1.2f); }
			if (Every(0, 0.02f, 0.08f)) { Drop({ Rand(500.f, 1700.f), 5.f, 0.04f, 0.12f }); }
			const float X = N.Next(), Y = N.Next(); return (0.5f * (B.Go(X) - 0.5f * A.Go(X)) + 1.5f * S.Go(Y)) * (0.86f + 0.2f * Is[0]);
		}
		case Kind::Drips:
		{
			if (b) { A.Set(260.f, Rate); }
			if (Every(0, 0.35f, 1.4f))
			{
				// Into a pool in a cave: the drop, its little crown, and the walls answering.
				const float Hz = Rand(750.f, 1900.f), G = Rand(0.5f, 1.f);
				Drop({ Hz, 6.f, 0.07f, G }); Drop({ Hz * 2.4f, 2.f, 0.025f, 0.3f * G, 0.009f }); Drop({ Hz, 6.f, 0.09f, 0.34f * G, 0.17f }); Drop({ Hz * 0.99f, 6.f, 0.11f, 0.17f * G, 0.36f }); Drop({ Hz * 0.98f, 6.f, 0.12f, 0.08f * G, 0.58f });
			}
			return 0.05f * A.Go(N.Next());
		}
		case Kind::Bubbles:
		{
			if (b) { A.Set(240.f, Rate); }
			if (Every(0, 0.018f, 0.12f)) { const float U = N.Unit(); Drop({ Rand(190.f, 760.f), Rand(3.f, 8.f), Rand(0.06f, 0.16f), 0.2f + 0.6f * U * U }); }
			return 0.12f * A.Go(N.Next());
		}
		case Kind::Fire:
		{
			if (b) { A.Set(130.f, Rate); B.Set(750.f, Rate); R[0].Set(1700.f * F, 2.f, Rate); R[1].Set(4300.f * F, 2.5f, Rate); Drift(0, 5.f, 7.f); }
			if (Chance(9.f)) { const float U = N.Unit(); E[0] = 0.3f + 2.6f * U * U * U; }
			if (Chance(70.f)) { E[1] = 0.5f * N.Unit(); }
			const float X = N.Next(), Snap = X * (Fade(E[0], 0.0028f) + Fade(E[1], 0.0008f));
			return 0.7f * R[0].Go(Snap) + 0.8f * R[1].Go(Snap) + 0.5f * (B.Go(X) - A.Go(X)) * (0.35f + 0.75f * Is[0]);
		}
		case Kind::Leaves:
		{
			if (b) { B.Set(2600.f * F, Rate); A.Set(9000.f, Rate); Drift(0, 0.8f, 1.6f); }
			const float Gust = Is[0] * Is[0]; if (Chance(30.f + 420.f * Gust)) { E[0] = std::min(1.6f, E[0] + 0.7f * N.Unit()); }
			const float X = N.Next(), High = X - B.Go(X); return A.Go(High) * (0.05f + 0.2f * Gust + 0.55f * Fade(E[0], 0.006f) * (0.3f + Gust));
		}
		case Kind::Earthquake:
		{
			if (b) { S.Set(75.f * F, Rate); B.Set(380.f, Rate); A.Set(110.f, Rate); Drift(0, 9.f, 14.f); Drift(1, 0.7f, 1.f); }
			if (Chance(7.f)) { Drop({ Rand(150.f, 520.f), -2.f, 0.07f, 0.35f * N.Unit() }); E[0] = N.Unit(); }
			const float X = N.Next(), Y = N.Next(), Shake = 0.35f + 0.9f * Is[0] * (0.5f + 0.5f * Is[1]);
			return std::tanh(5.2f * S.Go(X) * Shake + 1.1f * (B.Go(Y) - A.Go(Y)) * Shake * Shake + 0.5f * Y * Fade(E[0], 0.004f));
		}
		case Kind::Birds:
		{
			// Three of them, each with its own height and its own phrases.
			float Sum = 0.f; static constexpr float Home[3] = { 2700.f, 3900.f, 5300.f }, Loud[3] = { 0.5f, 0.34f, 0.24f };
			for (int I = 0; I < 3; ++I)
			{
				Caller& C = Callers[I]; C.Wait -= Dt;
				if (bFresh) { C.Wait = 0.12f + 0.55f * static_cast<float>(I); }
				if (C.Wait <= 0.f)
				{
					if (C.Left <= 0) { C.Left = 2 + static_cast<int>(N.Unit() * 6.f); C.Sec = Rand(0.045f, 0.16f); C.From = Home[I] * Rand(0.85f, 1.2f); C.To = C.From * Rand(0.72f, 1.45f); C.Gap = C.Sec * Rand(0.25f, 0.8f); }
					C.T = 0.f; C.bOn = true; --C.Left; C.Wait = C.Sec + (C.Left > 0 ? C.Gap : Rand(0.5f, 2.2f));
				}
				if (!C.bOn) { continue; }
				const float Q = C.T / C.Sec; C.T += Dt; if (Q >= 1.f) { C.bOn = false; continue; }
				P[I].Go((C.From + (C.To - C.From) * Q * Q) * F, Rate); const float W = std::sin(3.14159f * Q); Sum += Loud[I] * W * W * (P[I].Sin() + 0.12f * P[I].Sin(2.f));
			}
			return Sum;
		}
		case Kind::Frogs:
		{
			float Sum = 0.f; static constexpr float Hollow[3] = { 620.f, 980.f, 1750.f }, Beats[3] = { 42.f, 61.f, 88.f };
			for (int I = 0; I < 3; ++I)
			{
				Caller& C = Callers[I]; C.Wait -= Dt;
				if (bFresh) { C.Wait = 0.1f + 0.4f * static_cast<float>(I); R[I].Set(Hollow[I] * F, 9.f, Rate); R[I + 3].Set(Hollow[I] * 2.35f * F, 8.f, Rate); }
				if (C.Wait <= 0.f) { C.Sec = Rand(0.16f, 0.34f); C.T = 0.f; C.bOn = true; C.From = Beats[I] * Rand(0.9f, 1.1f); C.Wait = C.Sec + (N.Unit() < 0.6f ? Rand(0.12f, 0.3f) : Rand(0.6f, 1.7f)); }
				float X = 0.f; if (C.bOn) { const float Q = C.T / C.Sec; C.T += Dt; if (Q >= 1.f) { C.bOn = false; } else { P[I].Go(C.From * (1.f + 0.25f * Q), Rate); X = std::exp(-7.f * P[I].P) * (0.4f + 0.6f * N.Next()) * std::sin(3.14159f * Q); } }
				Sum += (R[I].Go(X) + 0.5f * R[I + 3].Go(X)) * (I == 2 ? 0.5f : 1.f);
			}
			return Sum;
		}
		case Kind::Bees:
		{
			// Six of them, near and far, none at the same pitch; a wing beat is a buzz with much on top.
			if (b) { for (int I = 0; I < 5; ++I) { Drift(I, 3.f, 5.f); } R[0].Set(900.f * F, 0.9f, Rate); R[1].Set(3200.f * F, 1.1f, Rate); A.Set(260.f, Rate); }
			static constexpr float Wing[6] = { 183.f, 209.f, 228.f, 241.f, 262.f, 196.f }; float X = 0.f;
			for (int I = 0; I < 6; ++I) { const float W = Is[I % 5], Near = Is[(I + 2) % 5]; X += Buzz(I, Wing[I] * (0.88f + 0.26f * W) * F) * (0.08f + 0.9f * Near * Near); }
			X *= 1.f + 0.35f * N.Next(); X -= A.Go(X); return 0.4f * R[0].Go(X) + 0.5f * R[1].Go(X);
		}
		// ------------------------------------------------------------------------------------ motors and machines
		case Kind::Motorbike:
		{
			// Two cylinders that don't fire evenly: potato, potato.
			if (b) { R[0].Set(125.f * F, 1.6f, Rate); R[1].Set(410.f * F, 2.f, Rate); R[2].Set(1250.f * F, 1.6f, Rate); B.Set(3600.f, Rate); Drift(0, 0.7f, 1.2f); }
			P[0].Go((21.f + 9.f * Is[0]) * F, Rate); const float Q1 = P[0].P, Q2 = Q1 >= 0.4f ? Q1 - 0.4f : Q1 + 0.6f;
			const float Bang = std::exp(-13.f * Q1) * (1.f - std::exp(-140.f * Q1)) + 0.85f * std::exp(-13.f * Q2) * (1.f - std::exp(-140.f * Q2)), X = B.Go(Bang * (1.5f + 0.75f * N.Next()) - 0.18f);
			return std::tanh(1.3f * (0.9f * R[0].Go(X) + 0.8f * R[1].Go(X) + 0.55f * R[2].Go(X)));
		}
		case Kind::Truck:
		{
			// A big slow diesel: the deep push, and the knock of the fuel in every cylinder.
			if (b) { R[0].Set(72.f * F, 1.8f, Rate); R[1].Set(165.f * F, 1.6f, Rate); R[2].Set(1300.f * F, 3.f, Rate); R[3].Set(2700.f * F, 3.f, Rate); A.Set(900.f, Rate); Drift(0, 0.5f, 0.9f); }
			const float Q = Push((6.1f + 0.7f * Is[0]) * F, 6, 5.f, 0.4f), X = N.Next(), Knock = X * Q * Q * Q * Beat;
			return std::tanh(1.5f * R[0].Go(Q - 0.16f) + 0.9f * R[1].Go(Q - 0.16f + 0.12f * X) + 0.7f * R[2].Go(Knock) + 0.45f * R[3].Go(Knock) + 0.25f * A.Go(X) * (0.4f + Q));
		}
		case Kind::RaceCar:
		{
			// Up through the gears for ever: the note climbs, drops a third with every change, climbs again.
			if (b) { P[3].Go(base::Block / 3.4f, Rate); const float G = P[3].P; Hz0 = (92.f + 105.f * std::pow(G, 0.7f)) * F; E[0] = G < 0.03f ? 0.2f : 1.f; R[0].Set(260.f * F, 0.9f, Rate); R[1].Set(900.f * F, 1.f, Rate); R[2].Set(2600.f * F, 0.9f, Rate); B.Set(6500.f, Rate); }
			// Every push is a small blast of its own strength, and the road and the air roar along.
			if (P[0].Go(Hz0, Rate)) { Beat = Rand(0.35f, 1.f); }
			const float Part = P[0].P, Bang = Beat * std::exp(-4.f * Part) * (1.f - std::exp(-50.f * Part)), Air = N.Next(); E[1] += 0.004f * (E[0] - E[1]);
			const float X = std::tanh(3.f * (Bang - 0.13f) * (1.f + 0.9f * Air) + 0.3f * Air);
			return std::tanh(1.5f * B.Go(0.8f * R[0].Go(X) + 0.7f * R[1].Go(X) + 0.6f * R[2].Go(X))) * (0.25f + 0.75f * E[1]);
		}
		case Kind::Jet:
		{
			if (b) { S.Set(170.f * F, Rate); A.Set(500.f, Rate); B.Set(3600.f * F, Rate); Drift(0, 0.8f, 1.f); R[0].Set(1500.f * F, 1.f, Rate); }
			P[0].Go((2750.f + 40.f * Is[0]) * F, Rate); P[1].Go((4180.f + 60.f * Is[0]) * F, Rate); const float X = N.Next(), Y = N.Next();
			return std::tanh(2.2f * S.Go(X) + 0.45f * (B.Go(Y) - 0.6f * A.Go(Y)) + 0.16f * R[0].Go(X)) * (0.85f + 0.2f * Is[0]) + 0.05f * P[0].Sin() + 0.03f * P[1].Sin();
		}
		case Kind::Rocket:
		{
			if (b) { S.Set(105.f * F, Rate); B.Set(1500.f * F, Rate); Drift(0, 12.f, 16.f); }
			if (Chance(55.f)) { E[0] = 0.4f + 0.9f * N.Unit(); }
			const float X = N.Next(), Y = N.Next(), Tear = Fade(E[0], 0.004f);      // the air tears: single steep cracks in the roar
			return std::tanh(5.f * S.Go(X) * (0.7f + 0.5f * Is[0]) + 0.9f * B.Go(Y) * (0.7f + 1.6f * Tear) + 0.25f * Y * Tear);
		}
		case Kind::Spaceship:
		{
			if (b) { P[3].Go(base::Block * 0.13f, Rate); R[0].Set((330.f + 190.f * P[3].Sin()) * F, 3.5f, Rate); A.Set(700.f, Rate); }
			const float X = Buzz(0, 55.f * F) + Buzz(1, 55.5f * F) + 0.7f * Buzz(2, 82.7f * F) + 0.25f * N.Next(); P[4].Go(660.f * F, Rate); P[5].Go(5.3f, Rate);
			return 0.3f * R[0].Go(X) + 0.28f * A.Go(X) + 0.035f * P[4].Sin() * (1.f + 0.7f * P[5].Sin());
		}
		case Kind::ForceField:
		{
			if (b) { P[3].Go(base::Block * 0.7f, Rate); R[0].Set((750.f + 420.f * P[3].Sin()) * F, 5.f, Rate); }
			P[0].Go(94.f * F, Rate); P[1].Go(141.4f * F, Rate); P[2].Go(8.5f, Rate); P[4].Go(1410.f * F, Rate);
			const float Hum = std::tanh(2.6f * P[0].Sin() + 1.3f * P[1].Sin()); return 0.4f * Hum + 0.22f * R[0].Go(Hum + 0.35f * N.Next()) + 0.05f * P[4].Sin() * (0.5f + 0.5f * P[2].Sin());
		}
		case Kind::Siren:
		{
			if (b) { P[3].Go(base::Block / 2.6f, Rate); const float Q = P[3].P; Hz0 = (560.f + 880.f * (Q < 0.42f ? std::sin(1.5708f * Q / 0.42f) : 0.5f + 0.5f * std::cos(3.14159f * (Q - 0.42f) / 0.58f))) * F; R[0].Set(1500.f, 1.4f, Rate); A.Set(4200.f, Rate); }
			P[0].Go(Hz0, Rate); const float X = std::tanh(3.4f * P[0].Sin() + 0.5f); return 0.4f * A.Go(X) + 0.35f * R[0].Go(X);
		}
		case Kind::Alarm:
		{
			if (b) { P[3].Go(base::Block * 2.4f, Rate); Hz0 = (P[3].P < 0.5f ? 960.f : 770.f) * F; A.Set(5200.f, Rate); R[0].Set(2600.f, 2.f, Rate); }
			const float X = Square(0, Hz0); return 0.6f * A.Go(X) + 0.3f * R[0].Go(X);
		}
		case Kind::Drill:
		{
			if (b) { Drift(0, 4.f, 6.f); R[0].Set(870.f * F, 2.2f, Rate); R[1].Set(2350.f * F, 3.f, Rate); R[2].Set(4700.f * F, 2.f, Rate); }
			const float Hz = (212.f + 26.f * Is[0]) * F * std::min(1.f, 0.35f + 2.2f * T); const float X = Buzz(0, Hz); P[1].Go(6.93f * Hz, Rate);
			const float Bite = N.Next() * (0.35f + 0.65f * P[0].P); return std::tanh(0.35f * X + 0.55f * R[0].Go(X + 0.5f * Bite) + 0.5f * R[1].Go(0.7f * X + Bite) + 0.4f * R[2].Go(Bite) + 0.2f * P[1].Sin());
		}
		case Kind::Saw:
		{
			// Forward it bites, back it slides; the teeth are a rasp in the noise and the plank answers low.
			P[1].Go(1.6f * F, Rate); const bool bBite = P[1].P < 0.5f; const float Q = bBite ? 2.f * P[1].P : 2.f * P[1].P - 1.f, Speed = std::sqrt(std::max(0.f, std::sin(3.14159f * Q)));
			if (b) { R[0].Set((bBite ? 1700.f : 2300.f) * F * (0.8f + 0.3f * Speed), 0.9f, Rate); R[1].Set(4800.f * F, 0.9f, Rate); R[2].Set(330.f * F, 2.5f, Rate); }
			P[0].Go(90.f + 120.f * Speed, Rate); const float X = N.Next() * Speed * (0.4f + 0.9f * P[0].P * P[0].P) * (bBite ? 1.f : 0.6f);
			return 0.75f * R[0].Go(X) + 0.45f * R[1].Go(X) + 0.45f * R[2].Go(X);
		}
		case Kind::Electricity:
		{
			if (b) { Drift(0, 14.f, 40.f); R[0].Set(2900.f * F, 1.6f, Rate); R[1].Set(6300.f, 1.6f, Rate); B.Set(700.f, Rate); }
			if (P[0].Go(100.f, Rate)) { Beat = Is[0] > 0.45f ? Rand(0.3f, 1.4f) : 0.12f * N.Unit(); }
			if (Chance(5.f)) { E[0] = 2.f; }
			const float X = N.Next() * (Beat * std::exp(-9.f * P[0].P) + Fade(E[0], 0.006f)), Hum = std::tanh(6.f * P[0].Sin());
			return 0.8f * R[0].Go(X) + 0.7f * R[1].Go(X) + 0.09f * (Hum - B.Go(Hum));
		}
		case Kind::Static:
		{
			if (b) { A.Set(500.f, Rate); B.Set(6500.f, Rate); Drift(0, 5.f, 9.f); }
			if (Chance(24.f)) { E[0] = 1.6f * N.Unit(); }
			const float X = N.Next(); return (B.Go(X) - A.Go(X)) * (0.45f + 0.25f * Is[0]) + N.Next() * Fade(E[0], 0.0007f);
		}
		case Kind::Clock:
		{
			if (Every(0, 0.5f, 0.5f)) { Axle ^= 1; const float U = Axle ? 1.f : 0.8f; Drop({ 2350.f * U, 0.f, 0.03f, 0.6f }); Drop({ 3900.f * U, 0.f, 0.022f, 0.5f }); Drop({ 6100.f * U, 0.f, 0.014f, 0.35f }); Drop({ 1150.f * U, 0.f, 0.03f, 0.3f }); Drop({ 3200.f * U, 0.f, 0.02f, 0.28f, 0.011f }); Drop({ 5000.f * U, 0.f, 0.014f, 0.2f, 0.021f }); E[0] = 0.5f; }
			return N.Next() * Fade(E[0], 0.0007f);
		}
		case Kind::Heartbeat:
		{
			// The valves: the deep one, then the shorter, higher one.
			if (b) { A.Set(190.f, Rate); }
			if (Every(0, 0.84f, 0.86f)) { Drop({ 66.f, -2.f, 0.2f, 1.f }); Drop({ 118.f, -2.f, 0.12f, 0.5f }); Drop({ 196.f, -2.f, 0.06f, 0.18f }); Drop({ 84.f, -2.f, 0.15f, 0.7f, 0.29f }); Drop({ 150.f, -2.f, 0.08f, 0.35f, 0.29f }); E[0] = 1.f; }
			return 0.9f * A.Go(N.Next()) * Fade(E[0], 0.025f);
		}
		case Kind::Applause:
		{
			// Every clap is somebody else's: a new hollow, a new distance. Behind them the many you can't tell apart.
			float Sum = 0.f; if (b) { Drift(0, 1.5f, 2.f); A.Set(500.f, Rate); }
			for (int I = 0; I < 6; ++I)
			{
				Caller& C = Callers[I % 3]; float& Loud = I < 3 ? C.From : C.To;
				if (Chance(I < 2 ? 5.5f : 34.f)) { Loud = I < 2 ? Rand(1.2f, 2.f) : Rand(0.2f, 0.9f); R[I].Set(Rand(850.f, 2300.f) * F, 1.7f, Rate); }
				Sum += R[I].Go(N.Next() * Fade(Loud, I < 2 ? 0.007f : 0.0055f));
			}
			return (Sum - A.Go(Sum)) * (0.8f + 0.4f * Is[0]);
		}
		case Kind::Typing:
		{
			// Down and up again, every key a little different, the wide one now and then.
			if (b) { R[0].Set(3600.f * F, 1.f, Rate); R[1].Set(1500.f * F, 1.6f, Rate); }
			if (Every(0, 0.075f, 0.21f)) { const float G = Rand(0.55f, 1.f); const bool bWide = N.Unit() < 0.15f; Drop({ bWide ? 240.f : Rand(380.f, 560.f), 0.f, 0.028f, 0.22f * G }); Drop({ Rand(2100.f, 3300.f), 0.f, 0.012f, 0.25f * G }); E[0] = G; Due[1] = Rand(0.05f, 0.075f); E[2] = 0.45f * G; }
			if (E[2] > 0.f) { Due[1] -= Dt; if (Due[1] <= 0.f) { E[1] = E[2]; E[2] = 0.f; } }
			const float X = N.Next() * (Fade(E[0], 0.0045f) + Fade(E[1], 0.0025f)); return 1.1f * R[0].Go(X) + 0.7f * R[1].Go(X);
		}
		case Kind::Gallop:
		{
			if (b) { B.Set(850.f, Rate); }
			if (Every(0, 0.f, 0.f))
			{
				static constexpr float Next[3] = { 0.105f, 0.115f, 0.24f }, Loud[3] = { 0.75f, 0.9f, 1.f }; const float G = Loud[Axle] * Rand(0.85f, 1.f);
				Drop({ Rand(82.f, 98.f), -3.f, 0.12f, G }); Drop({ Rand(430.f, 600.f), -1.f, 0.05f, 0.42f * G }); Drop({ Rand(950.f, 1250.f), 0.f, 0.025f, 0.25f * G }); E[0] = G; Due[0] += Next[Axle] * Rand(0.96f, 1.04f) / F; Axle = (Axle + 1) % 3;
			}
			return 1.3f * B.Go(N.Next()) * Fade(E[0], 0.014f);
		}
		case Kind::MachineGun:
		{
			if (b) { B.Set((700.f + 3800.f * E[1]) * F, Rate); S.Set(650.f, Rate); }
			if (Every(0, 0.088f, 0.092f)) { E[0] = E[1] = 1.f; E[2] = std::min(1.f, E[2] + 0.45f); Drop({ 165.f, -7.f, 0.09f, 0.9f }); Drop({ Rand(2500.f, 2900.f), 0.f, 0.03f, 0.12f, 0.03f }); }
			const float X = N.Next(); return std::tanh(2.4f * (0.8f * X * Fade(E[0], 0.003f) + 1.5f * B.Go(X) * Fade(E[1], 0.024f) + 0.9f * S.Go(N.Next()) * Fade(E[2], 0.22f)));
		}
		// ------------------------------------------------------------------------------------ thunder and animals
		case Kind::Thunder:
		{
			// One tear close by, then it rolls away among the clouds, coming back twice.
			if (b) { S.Set((85.f + 420.f * std::exp(-T / 0.7f)) * F, Rate); B.Set((500.f + 4200.f * std::exp(-T / 0.22f)) * F, Rate); Drift(0, 5.f, 6.f); Drift(1, 17.f, 22.f); }
			if (bFresh || (T < 0.4f && Chance(9.f))) { E[0] = bFresh ? 0.6f : Rand(0.2f, 0.5f); }
			const float X = N.Next(), Y = N.Next(), Roll = std::exp(-T / 1.5f) + 0.75f * std::exp(-(T - 1.5f) * (T - 1.5f) * 5.f) + 0.5f * std::exp(-(T - 3.f) * (T - 3.f) * 3.f);
			return std::tanh(1.1f * B.Go(X) * Fade(E[0], 0.09f) + 7.5f * S.Go(Y) * std::min(1.f, T / 0.12f) * Roll * (0.2f + 0.9f * Is[0] + 0.45f * Is[1]));
		}
		case Kind::Dog:
		{
			// Twice: a jaw that snaps open and shut round a rough, breathy throat.
			const float X = T < 0.38f ? T : T - 0.38f;
			if (b)
			{
				static constexpr At Pitch[] = { { 0.f, 380.f }, { 0.03f, 640.f }, { 0.08f, 560.f }, { 0.15f, 260.f } }, Jaw[] = { { 0.f, 520.f }, { 0.035f, 1080.f }, { 0.09f, 900.f }, { 0.15f, 480.f } }, Lip[] = { { 0.f, 1300.f }, { 0.04f, 1900.f }, { 0.15f, 1200.f } };
				Hz0 = Path(Pitch, X) * F * (T < 0.38f ? 1.f : 0.95f); Mouth(Path(Jaw, X), Path(Lip, X), 3100.f); A.Set(5200.f, Rate);
			}
			P[1].Go(0.5f * Hz0, Rate); const float Loud = std::min(1.f, X / 0.008f) * std::exp(-std::pow(X / 0.09f, 3.f)), Rough = 1.f + 0.45f * P[1].Sin();
			return std::tanh(2.2f * Throat(Hz0 * (1.f + 0.12f * N.Next()), 0.75f, 0.85f, 0.5f) * Loud * Rough);
		}
		case Kind::Cat:
		{
			static constexpr At Pitch[] = { { 0.f, 470.f }, { 0.16f, 700.f }, { 0.45f, 720.f }, { 0.9f, 430.f } }, Jaw[] = { { 0.f, 380.f }, { 0.25f, 950.f }, { 0.5f, 980.f }, { 0.9f, 470.f } }, Lip[] = { { 0.f, 2500.f }, { 0.22f, 1950.f }, { 0.5f, 1550.f }, { 0.9f, 850.f } }, Loud[] = { { 0.f, 0.f }, { 0.07f, 0.55f }, { 0.28f, 1.f }, { 0.55f, 0.75f }, { 0.92f, 0.f } };
			if (b) { P[3].Go(base::Block * 6.f, Rate); Hz0 = Path(Pitch, T) * F * (1.f + 0.012f * P[3].Sin()); Mouth(Path(Jaw, T), Path(Lip, T), 3500.f); A.Set(4200.f, Rate); }
			return Throat(Hz0, 0.05f, 0.9f, 0.45f) * Path(Loud, T);
		}
		case Kind::Cow:
		{
			static constexpr At Pitch[] = { { 0.f, 92.f }, { 0.35f, 142.f }, { 1.3f, 150.f }, { 2.f, 100.f } }, Jaw[] = { { 0.f, 230.f }, { 0.45f, 470.f }, { 1.4f, 540.f }, { 2.f, 300.f } }, Lip[] = { { 0.f, 650.f }, { 0.6f, 930.f }, { 1.5f, 1050.f }, { 2.f, 700.f } }, Loud[] = { { 0.f, 0.f }, { 0.2f, 0.55f }, { 0.55f, 1.f }, { 1.5f, 0.85f }, { 2.f, 0.f } };
			if (b) { Drift(0, 16.f, 22.f); Hz0 = Path(Pitch, T) * F * (0.985f + 0.03f * Is[0]); Mouth(Path(Jaw, T), Path(Lip, T), 2350.f); A.Set(2300.f, Rate); }
			return Throat(Hz0, 0.06f, 0.6f, 0.2f) * Path(Loud, T);
		}
		case Kind::Rooster:
		{
			static constexpr At Pitch[] = { { 0.f, 480.f }, { 0.1f, 720.f }, { 0.22f, 640.f }, { 0.3f, 700.f }, { 0.44f, 820.f }, { 0.5f, 850.f }, { 0.62f, 1060.f }, { 0.76f, 980.f }, { 0.86f, 900.f }, { 1.05f, 1000.f }, { 1.5f, 840.f }, { 2.1f, 420.f } },
				Loud[] = { { 0.f, 0.f }, { 0.03f, 0.8f }, { 0.2f, 0.7f }, { 0.25f, 0.f }, { 0.31f, 0.f }, { 0.34f, 0.9f }, { 0.44f, 0.8f }, { 0.48f, 0.f }, { 0.53f, 0.f }, { 0.56f, 1.f }, { 0.74f, 0.9f }, { 0.8f, 0.1f }, { 0.88f, 1.f }, { 1.5f, 0.85f }, { 2.08f, 0.f } };
			if (b) { Hz0 = Path(Pitch, T) * F; Mouth(1500.f, 2700.f, 4200.f); A.Set(8000.f, Rate); }
			P[1].Go(0.5f * Hz0, Rate); return std::tanh(1.8f * Throat(Hz0 * (1.f + 0.05f * N.Next()), 0.22f, 1.f, 0.7f) * (0.75f + 0.35f * P[1].Sin())) * Path(Loud, T);
		}
		case Kind::Wolf:
		{
			static constexpr At Pitch[] = { { 0.f, 250.f }, { 0.45f, 520.f }, { 0.75f, 610.f }, { 2.3f, 590.f }, { 2.9f, 480.f }, { 3.5f, 300.f } }, Loud[] = { { 0.f, 0.f }, { 0.4f, 0.6f }, { 1.f, 1.f }, { 2.4f, 0.85f }, { 3.5f, 0.f } };
			if (b) { P[3].Go(base::Block * 4.6f, Rate); Hz0 = Path(Pitch, T) * F * (1.f + 0.012f * P[3].Sin() * std::min(1.f, T)); R[0].Set(Hz0, 7.f, Rate); }
			P[0].Go(Hz0, Rate); return (0.7f * P[0].Sin() + 0.3f * P[0].Sin(2.f) + 0.13f * P[0].Sin(3.f) + 0.06f * P[0].Sin(4.f) + 0.05f * R[0].Go(N.Next())) * Path(Loud, T);
		}
		case Kind::Owl:
		{
			static constexpr At Hoo[] = { { 0.f, 0.3f }, { 0.44f, 0.11f }, { 0.6f, 0.36f }, { 1.15f, 0.3f }, { 1.65f, 0.36f } }; float Loud = 0.f, Hz = 340.f;
			for (const At& H : Hoo) { const float Q = (T - H.T) / H.V; if (Q > 0.f && Q < 1.f) { Loud = std::pow(std::sin(3.14159f * Q), 0.6f); Hz = 345.f + 22.f * std::sin(3.14159f * Q); } }
			if (b) { R[0].Set(380.f * F, 6.f, Rate); }
			P[0].Go(Hz * F, Rate); return (P[0].Sin() + 0.16f * P[0].Sin(2.f) + 0.05f * P[0].Sin(3.f)) * Loud + 0.03f * R[0].Go(N.Next() * Loud);
		}
		case Kind::Snake:
		{
			static constexpr At Loud[] = { { 0.f, 0.f }, { 0.07f, 1.f }, { 0.9f, 0.75f }, { 1.5f, 0.f } };
			if (b) { B.Set(3600.f * F, Rate); R[0].Set(6900.f * F, 2.f, Rate); Drift(0, 22.f, 30.f); }
			const float X = N.Next(); return (0.35f * (X - B.Go(X)) + 0.3f * R[0].Go(X)) * Path(Loud, T) * (0.75f + 0.35f * Is[0]);
		}
		// ------------------------------------------------------------------------------------ moving about
		case Kind::Footstep: return 1.1f * Step(135.f, 1900.f, 1.1f, 0.012f, 0.f, 640.f, 0.03f, 0.2f);
		case Kind::FootstepGrass: return 2.0f * Step(88.f, 4200.f, 0.8f, 0.055f, 900.f, 0.f, 0.f, 0.f);
		case Kind::FootstepGravel: return 3.4f * Step(95.f, 2700.f, 1.3f, 0.06f, 380.f, 0.f, 0.f, 0.f);
		case Kind::FootstepSnow: return 2.6f * Step(80.f, 1500.f, 1.2f, 0.085f, 1500.f, 0.f, 0.f, 0.f);
		case Kind::FootstepWood: return 0.8f * Step(108.f, 1300.f, 1.2f, 0.009f, 0.f, 215.f, 0.13f, 0.4f);
		case Kind::FootstepMetal: return 0.8f * Step(150.f, 3200.f, 1.2f, 0.007f, 0.f, 540.f, 0.5f, 0.28f);
		case Kind::FootstepWater:
			if (T < 0.35f && Chance(75.f)) { Drop({ Rand(420.f, 1700.f), 6.f, 0.05f, 0.3f * N.Unit() }); }
			return 1.4f * Step(105.f, 1500.f, 0.7f, 0.07f, 0.f, 0.f, 0.f, 0.f);
		case Kind::Jump:
		{
			if (b) { A.Set(2600.f, Rate); Hz0 = 230.f * F * std::exp2(1.9f * std::pow(T / 0.34f, 0.7f)); }
			return A.Go(Square(0, Hz0)) * Hit(0.f, 0.008f, 0.16f);
		}
		case Kind::Whoosh:
		{
			static constexpr At Hz[] = { { 0.f, 320.f }, { 0.26f, 1500.f }, { 0.55f, 380.f } };
			if (b) { R[0].Set(Path(Hz, T) * F, 1.4f, Rate); R[1].Set(2.6f * Path(Hz, T) * F, 1.2f, Rate); }
			const float X = N.Next(), W = std::sin(3.14159f * std::pow(T / 0.55f, 0.85f)); return (R[0].Go(X) + 0.35f * R[1].Go(X)) * std::max(0.f, W * W * W);
		}
		case Kind::Splash:
		{
			if (bFresh) { Drop({ 150.f, 1.5f, 0.22f, 0.7f }); Drop({ 260.f, 3.f, 0.12f, 0.35f, 0.05f }); }
			if (b) { B.Set((1100.f + 6000.f * std::exp(-T / 0.16f)) * F, Rate); A.Set(250.f, Rate); }
			if (T > 0.12f && Chance(120.f * std::exp(-(T - 0.12f) * 3.2f))) { Drop({ Rand(480.f, 2300.f), Rand(3.f, 8.f), Rand(0.03f, 0.08f), 0.35f * N.Unit() }); }
			const float X = N.Next(); return (B.Go(X) - A.Go(X)) * (Hit(0.f, 0.004f, 0.07f) + 0.7f * Hit(0.07f, 0.07f, 0.2f));
		}
		// ------------------------------------------------------------------------------------ fights
		case Kind::Pistol: return Shot(0.f, 0.9f, 0.004f, 4200.f, 0.035f, 165.f, 0.07f, 800.f, 0.16f, 0.5f, 2.3f, b);
		case Kind::Rifle: return Shot(0.f, 1.1f, 0.0028f, 6000.f, 0.05f, 125.f, 0.1f, 1000.f, 0.34f, 0.8f, 3.f, b);
		case Kind::Shotgun: return Shot(0.f, 0.7f, 0.008f, 2700.f, 0.1f, 80.f, 0.17f, 520.f, 0.3f, 1.f, 3.f, b);
		case Kind::Cannon: return Shot(0.f, 0.35f, 0.01f, 950.f, 0.17f, 52.f, 0.42f, 190.f, 0.75f, 2.6f, 2.6f, b);
		case Kind::Explosion:
			if (T > 0.3f && T < 2.4f && Chance(38.f * std::exp(-(T - 0.3f) * 1.3f))) { Drop({ Rand(220.f, 1500.f), -1.f, 0.05f, 0.16f * N.Unit() }); }      // what comes down again
			return Shot(0.f, 0.7f, 0.016f, 2100.f, 0.32f, 44.f, 0.6f, 260.f, 0.95f, 2.6f, 3.f, b);
		case Kind::Laser:
		{
			if (b) { Hz0 = (170.f + 2500.f * std::exp(-T / 0.075f)) * F; A.Set(7000.f, Rate); }
			P[1].Go(47.f, Rate); return A.Go(0.6f * Buzz(0, Hz0 * (1.f + 0.05f * P[1].Sin())) + 0.5f * Square(2, 0.5f * Hz0)) * Hit(0.f, 0.002f, 0.12f);
		}
		case Kind::Ricochet:
		{
			static constexpr At Hz[] = { { 0.f, 4300.f }, { 0.18f, 3300.f }, { 0.5f, 2000.f }, { 1.f, 1000.f } };
			if (b) { P[3].Go(base::Block * 24.f, Rate); Hz0 = Path(Hz, T) * F * (1.f + 0.03f * P[3].Sin()); R[0].Set(Hz0, 14.f, Rate); }
			P[0].Go(Hz0, Rate); const float X = N.Next(); return 0.9f * X * Hit(0.f, 0.0002f, 0.003f) + (0.55f * P[0].Sin() + 0.14f * P[0].Sin(2.f) + 0.12f * R[0].Go(X)) * Hit(0.006f, 0.012f, 0.27f);
		}
		case Kind::Reload:
		{
			// The magazine out, the new one in, and the slide back and home. Steel on steel.
			static constexpr At Clicks[] = { { 0.f, 0.5f }, { 0.04f, 0.35f }, { 0.44f, 0.6f }, { 0.475f, 1.f }, { 0.78f, 0.7f }, { 0.81f, 0.45f }, { 0.955f, 1.f }, { 0.975f, 0.6f } };
			for (const At& C : Clicks) { if (Now(C.T)) { const float U = Rand(0.93f, 1.07f); Drop({ 1450.f * U, 0.f, 0.05f, 0.3f * C.V }); Drop({ 2620.f * U, 0.f, 0.07f, 0.34f * C.V }); Drop({ 4350.f * U, 0.f, 0.06f, 0.26f * C.V }); Drop({ 6800.f * U, 0.f, 0.04f, 0.18f * C.V }); if (C.V > 0.9f) { Drop({ 330.f, -1.f, 0.05f, 0.4f }); } E[0] = C.V; } }
			if (b) { R[0].Set(3900.f * F, 1.1f, Rate); R[1].Set(2100.f * F, 2.f, Rate); }
			const float Slide = (T > 0.06f && T < 0.24f ? 0.09f : 0.f) + (T > 0.81f && T < 0.95f ? 0.3f : 0.f), X = N.Next() * (1.4f * Fade(E[0], 0.006f) + Slide); return 0.8f * R[0].Go(X) + 0.5f * R[1].Go(X);
		}
		case Kind::SwordSwing:
		{
			static constexpr At Hz[] = { { 0.f, 700.f }, { 0.17f, 3100.f }, { 0.4f, 900.f } };
			if (b) { R[0].Set(Path(Hz, T) * F, 2.6f, Rate); R[1].Set(1.9f * Path(Hz, T) * F, 5.f, Rate); }
			const float X = N.Next(), W = std::sin(3.14159f * std::pow(std::min(1.f, T / 0.38f), 0.8f)); return (0.8f * R[0].Go(X) + 0.3f * R[1].Go(X)) * std::max(0.f, W * W * W);
		}
		case Kind::SwordHit:
		{
			// Two blades: the clash, the scrape as they part, and steel that sings unevenly.
			if (bFresh) { static constexpr float Hz[9] = { 1130.f, 1790.f, 2380.f, 3150.f, 4070.f, 5260.f, 6480.f, 7900.f, 9400.f }, Sec[9] = { 0.35f, 0.7f, 0.9f, 0.75f, 0.85f, 0.6f, 0.5f, 0.35f, 0.25f }; for (int I = 0; I < 9; ++I) { Drop({ Hz[I] * Rand(0.95f, 1.05f), 0.f, Sec[I], 0.24f }); Drop({ Hz[I] * Rand(1.02f, 1.09f), 0.f, 0.6f * Sec[I], 0.17f, 0.018f }); } }
			if (b) { B.Set(2200.f, Rate); R[0].Set((5200.f + 2500.f * T) * F, 1.8f, Rate); }
			const float X = N.Next(); return 1.2f * (X - B.Go(X)) * (Hit(0.f, 0.0002f, 0.009f) + 0.6f * Hit(0.018f, 0.001f, 0.02f)) + 0.35f * R[0].Go(X) * Hit(0.03f, 0.03f, 0.12f);
		}
		case Kind::Punch:
		{
			if (bFresh) { Drop({ 150.f, -8.f, 0.16f, 1.1f }); Drop({ 310.f, -7.f, 0.05f, 0.4f }); }
			if (b) { B.Set(900.f * F, Rate); R[0].Set(1700.f * F, 1.2f, Rate); }
			const float X = N.Next(); return std::tanh(2.6f * B.Go(X) * Hit(0.f, 0.001f, 0.022f) + 0.7f * R[0].Go(X) * Hit(0.f, 0.0005f, 0.007f));
		}
		case Kind::Arrow:
		{
			if (bFresh) { Drop({ 148.f, -1.f, 0.16f, 0.6f }); Drop({ 297.f, -1.f, 0.1f, 0.35f }); Drop({ 610.f, -1.f, 0.05f, 0.2f }); }
			if (Now(0.42f)) { Drop({ 185.f, -1.f, 0.11f, 1.f }); Drop({ 420.f, -1.f, 0.07f, 0.6f }); Drop({ 960.f, 0.f, 0.03f, 0.35f }); Drop({ 92.f, 0.f, 0.5f, 0.35f, 0.01f }); Drop({ 275.f, 0.f, 0.3f, 0.12f, 0.01f }); E[0] = 1.f; }
			if (b) { R[0].Set((3000.f - 2200.f * T) * F, 1.8f, Rate); }
			const float X = N.Next(); return 0.5f * R[0].Go(X) * (T < 0.42f ? std::sin(3.14159f * T / 0.42f) * 0.6f : 0.f) + X * Fade(E[0], 0.003f);
		}
		// ------------------------------------------------------------------------------------ things
		case Kind::DoorCreak:
		{
			// The hinge holds and slips, holds and slips; the wood answers.
			static constexpr At Slips[] = { { 0.f, 52.f }, { 0.4f, 118.f }, { 0.8f, 76.f }, { 1.35f, 205.f }, { 1.7f, 96.f } }, Loud[] = { { 0.f, 0.f }, { 0.12f, 0.8f }, { 0.7f, 0.55f }, { 1.3f, 1.f }, { 1.68f, 0.f } };
			if (b) { const float H = Path(Slips, T); R[0].Set((360.f + 1.1f * H) * F, 11.f, Rate); R[1].Set((870.f + 2.f * H) * F, 13.f, Rate); R[2].Set((1620.f + 3.f * H) * F, 13.f, Rate); R[3].Set((2750.f + 3.f * H) * F, 11.f, Rate); }
			float X = 0.f; if (P[0].Go(Path(Slips, T) * F * Beat, Rate)) { X = Rand(1.6f, 3.2f); Beat = Rand(0.86f, 1.16f); }
			return (0.7f * R[0].Go(X) + 0.8f * R[1].Go(X) + 0.6f * R[2].Go(X) + 0.3f * R[3].Go(X)) * Path(Loud, T);
		}
		case Kind::DoorSlam:
		{
			if (bFresh) { Drop({ 64.f, -0.5f, 0.3f, 0.9f }); Drop({ 118.f, 0.f, 0.22f, 0.7f }); Drop({ 187.f, 0.f, 0.17f, 0.5f }); Drop({ 296.f, 0.f, 0.11f, 0.35f }); Drop({ 455.f, 0.f, 0.07f, 0.25f }); }
			if (Now(0.022f)) { Drop({ 1750.f, 0.f, 0.05f, 0.22f }); Drop({ 2900.f, 0.f, 0.045f, 0.18f }); E[0] = 0.5f; }      // the latch falls in
			if (Now(0.11f)) { Drop({ 1750.f, 0.f, 0.03f, 0.1f }); Drop({ 187.f, 0.f, 0.1f, 0.2f }); E[0] = 0.25f; }           // and the frame shakes after it
			if (b) { B.Set(620.f * F, Rate); S.Set(300.f, Rate); R[0].Set(2400.f * F, 1.5f, Rate); }
			const float X = N.Next(); return std::tanh(2.6f * B.Go(X) * Hit(0.f, 0.0015f, 0.03f) + 2.2f * S.Go(N.Next()) * Hit(0.01f, 0.02f, 0.2f)) + 0.6f * R[0].Go(X * Fade(E[0], 0.006f));
		}
		case Kind::Knock:
		{
			// Three times on a wooden door: the knuckle, then the board.
			static constexpr At Hits[] = { { 0.f, 0.9f }, { 0.2f, 0.8f }, { 0.4f, 1.f } };
			if (b) { R[0].Set(310.f * F, 4.f, Rate); R[1].Set(760.f * F, 4.f, Rate); R[2].Set(1650.f * F, 3.f, Rate); }
			for (const At& H : Hits) { if (Now(H.T)) { const float U = Rand(0.97f, 1.03f); Drop({ 152.f * U, 0.f, 0.1f, 0.5f * H.V }); Drop({ 318.f * U, 0.f, 0.075f, 0.5f * H.V }); Drop({ 655.f * U, 0.f, 0.05f, 0.35f * H.V }); E[0] = 1.6f * H.V; E[1] = 0.22f * H.V; } }
			const float X = N.Next() * (Fade(E[0], 0.004f) + Fade(E[1], 0.05f)); return 0.9f * R[0].Go(X) + 0.8f * R[1].Go(X) + 0.6f * R[2].Go(X);
		}
		case Kind::Doorbell:
		{
			static constexpr Note Two[] = { { 0.f, 659.26f, 1.9f, 0.7f }, { 0.62f, 523.25f, 2.4f, 0.75f } };
			if (bFresh || Now(0.62f)) { const float Hz = bFresh ? 659.26f : 523.25f; Drop({ 2.76f * Hz, 0.f, 0.5f, 0.12f }); Drop({ 5.4f * Hz, 0.f, 0.12f, 0.09f }); }
			return Tune(Two, true, 0.f);
		}
		case Kind::GlassBreak:
		{
			if (bFresh) { for (int I = 0; I < 9; ++I) { Drop({ Rand(1900.f, 7800.f), 0.f, Rand(0.12f, 0.45f), 0.3f }); } }
			if (T > 0.02f && Chance(150.f * std::exp(-T / 0.26f))) { Drop({ Rand(2400.f, 9800.f), 0.f, Rand(0.04f, 0.3f), 0.32f * N.Unit() }); }
			if (b) { B.Set(2100.f, Rate); }
			const float X = N.Next(); return (X - B.Go(X)) * (1.1f * Hit(0.f, 0.0003f, 0.012f) + 0.28f * Hit(0.03f, 0.03f, 0.13f));
		}
		case Kind::WoodBreak:
		{
			// It bends, cracks through, and splinters.
			if (bFresh || Chance(60.f * std::exp(-T / 0.16f))) { const float G = bFresh ? 1.f : Rand(0.15f, 0.9f); E[0] = std::max(E[0], 1.5f * G); E[1] = std::max(E[1], 0.3f * G); Drop({ Rand(260.f, 520.f), -1.f, 0.04f, 0.3f * G }); }
			if (b) { R[0].Set(1050.f * F, 1.2f, Rate); R[1].Set(2700.f * F, 1.1f, Rate); R[2].Set(480.f * F, 2.f, Rate); }
			const float X = N.Next() * (Fade(E[0], 0.0035f) + Fade(E[1], 0.028f)); return 0.9f * R[0].Go(X) + 0.9f * R[1].Go(X) + 0.5f * R[2].Go(X);
		}
		case Kind::MetalHit:
		{
			if (bFresh) { static constexpr float Hz[9] = { 287.f, 466.f, 731.f, 1094.f, 1530.f, 2085.f, 2790.f, 3620.f, 4700.f }; for (int I = 0; I < 9; ++I) { Drop({ Hz[I] * Rand(0.98f, 1.02f), 0.f, 1.7f / (1.f + 0.32f * I), 0.42f / (1.f + 0.13f * I) }); if (I < 4) { Drop({ Hz[I] * 1.007f, 0.f, 1.3f / (1.f + 0.3f * I), 0.16f }); } } }
			return 0.8f * N.Next() * Hit(0.f, 0.0002f, 0.0025f);
		}
		case Kind::Chain:
		{
			static constexpr At Rattle[] = { { 0.f, 70.f }, { 0.25f, 55.f }, { 0.5f, 20.f }, { 0.7f, 62.f }, { 1.05f, 30.f }, { 1.25f, 0.f } };
			if (bFresh || Chance(Path(Rattle, T))) { const float Hz = Rand(1900.f, 5600.f), G = Rand(0.12f, 0.5f), Sec = Rand(0.03f, 0.13f); Drop({ Hz, 0.f, Sec, G }); Drop({ Hz * 1.47f, 0.f, 0.7f * Sec, 0.6f * G }); E[0] = G; }
			return 0.6f * N.Next() * Fade(E[0], 0.0012f);
		}
		case Kind::CameraShutter:
		{
			if (bFresh || Now(0.095f)) { const float G = bFresh ? 1.f : 0.75f; Drop({ 620.f, 0.f, 0.03f, 0.5f * G }); Drop({ 1850.f, 0.f, 0.02f, 0.45f * G }); Drop({ 3300.f, 0.f, 0.016f, 0.4f * G }); Drop({ 2600.f, 0.f, 0.012f, 0.3f * G, 0.013f }); E[0] = G; }
			if (b) { R[0].Set(5200.f * F, 1.2f, Rate); }
			return R[0].Go(N.Next() * (Fade(E[0], 0.004f) + (T > 0.02f && T < 0.09f ? 0.05f : 0.f)));
		}
		case Kind::ChurchBell:
		{
			// Hum, prime, the minor third that makes a bell a bell, fifth, octave and what lies above. Each is two that beat.
			if (bFresh) { static constexpr float Of[10] = { 0.5f, 1.f, 1.19f, 1.5f, 2.f, 2.52f, 3.01f, 4.03f, 5.2f, 6.4f }, G[10] = { 0.2f, 0.3f, 0.36f, 0.16f, 0.5f, 0.2f, 0.34f, 0.26f, 0.18f, 0.12f }, Sec[10] = { 6.f, 5.f, 4.6f, 3.f, 4.f, 2.2f, 2.6f, 1.7f, 1.1f, 0.7f }; for (int I = 0; I < 10; ++I) { Drop({ 392.f * Of[I], 0.f, Sec[I], 0.7f * G[I] }); Drop({ 392.f * Of[I] * (1.0012f + 0.0004f * I), 0.f, 0.9f * Sec[I], 0.4f * G[I] }); } }
			if (b) { R[0].Set(2600.f * F, 1.f, Rate); }
			return 0.9f * R[0].Go(N.Next() * Hit(0.f, 0.0003f, 0.012f));
		}
		case Kind::BikeBell:
		{
			// The little wheel inside strikes the dome again and again.
			if (bFresh) { static constexpr float Hz[5] = { 2310.f, 2333.f, 4870.f, 7900.f, 3560.f }; for (int I = 0; I < 5; ++I) { Drop({ Hz[I], 0.f, 1.1f - 0.16f * I, 0.02f }); } }
			if (bFresh || ((T < 0.2f || (T > 0.4f && T < 0.62f)) && Every(1, 0.034f, 0.04f))) { static constexpr float G[5] = { 0.4f, 0.32f, 0.24f, 0.14f, 0.12f }; for (int I = 0; I < 5; ++I) { Pings[I].E = std::max(Pings[I].E, 0.f) * 0.35f + G[I]; } E[0] = 0.35f; }
			return N.Next() * Fade(E[0], 0.0009f);
		}
		case Kind::Whistle:
		{
			static constexpr At Loud[] = { { 0.f, 0.f }, { 0.03f, 1.f }, { 0.68f, 0.95f }, { 0.8f, 0.f } };
			P[1].Go(37.f, Rate); if (b) { R[0].Set(3000.f * F, 5.f, Rate); }      // the pea goes round
			P[0].Go((2820.f + 130.f * P[1].Sin()) * F, Rate); return ((P[0].Sin() + 0.18f * P[0].Sin(2.f)) * (0.68f + 0.32f * P[1].Sin()) + 0.09f * R[0].Go(N.Next())) * Path(Loud, T);
		}
		case Kind::Firework:
		{
			// Up with a hiss, one deep bang in the sky with its echo, and a rain of tiny crackles.
			float Rise = 0.f; if (T < 0.75f) { if (b) { R[0].Set((1500.f + 2600.f * T) * F, 3.f, Rate); } Rise = 0.22f * R[0].Go(N.Next()) * std::min(1.f, T * 6.f) * (1.f - 0.8f * T); }
			if (T > 1.f && Chance(170.f * std::exp(-(T - 1.f) * 1.1f))) { const float U = N.Unit(); E[1] = 0.1f + 0.7f * U * U; }
			if (b) { R[1].Set(4600.f * F, 0.9f, Rate); }
			const float Bang = Shot(0.8f, 0.12f, 0.004f, 700.f, 0.16f, 55.f, 0.32f, 230.f, 0.75f, 2.6f, 2.8f, b); return Rise + 0.95f * Bang + 1.1f * R[1].Go(N.Next() * Fade(E[1], 0.0014f));
		}
		case Kind::TireScreech:
		{
			static constexpr At Hz[] = { { 0.f, 1080.f }, { 0.3f, 960.f }, { 1.2f, 830.f }, { 1.6f, 640.f } }, Loud[] = { { 0.f, 0.f }, { 0.05f, 0.9f }, { 1.1f, 1.f }, { 1.6f, 0.f } };
			if (b) { Drift(0, 40.f, 60.f); Hz0 = Path(Hz, T) * F * (0.97f + 0.06f * Is[0]); R[0].Set(1.1f * Hz0, 3.f, Rate); R[1].Set(2.6f * Hz0, 3.f, Rate); }
			const float X = N.Next(), Y = Buzz(0, Hz0 * (1.f + 0.05f * X)) + 0.7f * Buzz(1, 1.027f * Hz0) + 0.9f * X; return std::tanh(0.4f * R[0].Go(Y) + 0.3f * R[1].Go(Y)) * Path(Loud, T);
		}
		case Kind::ShipHorn:
		{
			static constexpr At Loud[] = { { 0.f, 0.f }, { 0.22f, 1.f }, { 2.8f, 1.f }, { 3.35f, 0.f } };
			if (b) { A.Set(1500.f, Rate); R[0].Set(330.f * F, 1.6f, Rate); R[1].Set(720.f * F, 2.f, Rate); }
			const float X = Buzz(0, 92.f * F) + 0.8f * Buzz(1, 92.5f * F) + 0.7f * Buzz(2, 138.4f * F) + 0.08f * N.Next(); return std::tanh(0.5f * A.Go(X) + 0.3f * R[0].Go(X) + 0.2f * R[1].Go(X)) * Path(Loud, T);
		}
		// ------------------------------------------------------------------------------------ menus, points, magic
		case Kind::Click:
			if (bFresh) { Drop({ 1900.f, 0.f, 0.018f, 0.7f }); Drop({ 3700.f, 0.f, 0.009f, 0.35f }); E[0] = 0.4f; }
			return N.Next() * Fade(E[0], 0.0004f);
		case Kind::Confirm: { static constexpr Note W[] = { { 0.f, 783.99f, 0.22f, 0.6f }, { 0.085f, 1174.66f, 0.5f, 0.7f } }; return Tune(W, true, 0.f); }
		case Kind::Error: { static constexpr Note W[] = { { 0.f, 207.65f, 0.4f, 0.8f }, { 0.17f, 155.56f, 0.75f, 0.9f } }; return Tune(W, false, 1500.f); }
		case Kind::Notification: { static constexpr Note W[] = { { 0.f, 1046.5f, 0.6f, 0.55f }, { 0.13f, 1396.91f, 0.6f, 0.55f }, { 0.26f, 1760.f, 0.9f, 0.6f } }; return Tune(W, true, 0.f); }
		case Kind::Coin:
		{
			static constexpr Note W[] = { { 0.f, 1396.91f, 0.3f, 0.45f }, { 0.07f, 2093.f, 0.8f, 0.5f } };
			if (Now(0.07f)) { Drop({ 4186.f, 0.f, 0.35f, 0.22f }); Drop({ 6300.f, 0.f, 0.18f, 0.12f }); }
			return Tune(W, false, 7000.f);
		}
		case Kind::PowerUp:
		{
			// Climbs in steps, and every step slides a little further up.
			if (b) { const float Q = std::floor(T / 0.075f); Hz0 = 261.63f * F * std::exp2((Q * 3.f + 2.f * (T / 0.075f - Q)) / 12.f); A.Set(4200.f, Rate); }
			return A.Go(Square(0, std::min(Hz0, 2400.f))) * (T < 0.8f ? 0.7f : 0.7f * std::max(0.f, (0.95f - T) / 0.15f));
		}
		case Kind::PowerDown:
		{
			if (b) { P[3].Go(base::Block * 13.f, Rate); Hz0 = 880.f * F * std::exp2(-2.8f * T / 0.95f) * (1.f + 0.04f * P[3].Sin()); A.Set(2600.f, Rate); }
			return A.Go(Square(0, Hz0)) * 0.7f * (1.f - 0.5f * T / 0.95f);
		}
		case Kind::LevelUp:
		{
			static constexpr Note W[] = { { 0.f, 392.f, 0.4f, 0.45f }, { 0.11f, 523.25f, 0.4f, 0.45f }, { 0.22f, 659.26f, 0.4f, 0.5f }, { 0.33f, 783.99f, 0.4f, 0.5f }, { 0.48f, 1046.5f, 1.3f, 0.6f } };
			if (Now(0.48f)) { Drop({ 659.26f, 0.f, 1.2f, 0.3f }); Drop({ 783.99f, 0.f, 1.2f, 0.3f }); Drop({ 2093.f, 0.f, 0.8f, 0.16f }); }
			return Tune(W, false, 3800.f);
		}
		case Kind::GameOver:
		{
			static constexpr Note W[] = { { 0.f, 587.33f, 0.7f, 0.5f }, { 0.32f, 523.25f, 0.7f, 0.5f }, { 0.64f, 466.16f, 0.7f, 0.5f }, { 0.96f, 392.f, 3.f, 0.6f } };
			if (Now(0.96f)) { Drop({ 196.f, 0.f, 1.6f, 0.4f }); Drop({ 233.08f, 0.f, 1.5f, 0.25f }); }
			if (b) { P[3].Go(base::Block * 5.5f, Rate); }
			const float X = Tune(W, false, 1900.f); if (b && T > 1.2f) { Hz0 = 392.f * F * (1.f + 0.012f * P[3].Sin()) * std::exp2(-0.12f * (T - 1.2f)); } return X;
		}
		case Kind::Countdown: { static constexpr Note W[] = { { 0.f, 659.26f, 0.32f, 0.6f }, { 1.f, 659.26f, 0.32f, 0.6f }, { 2.f, 659.26f, 0.32f, 0.6f }, { 3.f, 1318.51f, 1.f, 0.6f } }; return Tune(W, false, 3000.f); }
		case Kind::Heal:
		{
			static constexpr Note W[] = { { 0.f, 523.25f, 1.3f, 0.35f }, { 0.12f, 659.26f, 1.3f, 0.35f }, { 0.24f, 783.99f, 1.3f, 0.35f }, { 0.36f, 987.77f, 1.3f, 0.35f }, { 0.48f, 1318.51f, 1.4f, 0.35f } };
			if (b) { R[0].Set((900.f + 3600.f * T) * F, 3.f, Rate); }
			const float X = N.Next(); return Tune(W, true, 0.f) + 0.07f * R[0].Go(X) * std::max(0.f, std::sin(3.14159f * T / 1.6f));
		}
		case Kind::MagicSpell:
		{
			static constexpr float Five[5] = { 1.f, 1.125f, 1.25f, 1.5f, 1.6667f };
			if (T < 1.3f && Every(0, 0.018f, 0.05f)) { const int I = static_cast<int>(N.Unit() * 4.99f); Drop({ 1046.5f * Five[I] * std::exp2(std::floor(0.4f + 1.9f * T * N.Unit())), 0.f, Rand(0.25f, 0.7f), 0.2f }); }
			if (b) { R[0].Set((600.f + 3400.f * T / 1.9f) * F, 3.5f, Rate); }
			return 0.2f * R[0].Go(N.Next()) * std::max(0.f, std::sin(3.14159f * T / 1.9f));
		}
		case Kind::Teleport:
		{
			if (b) { Hz0 = 140.f * F * std::exp2(3.6f * std::pow(std::min(1.f, T / 0.95f), 1.5f)); R[0].Set(2.f * Hz0, 4.f, Rate); }
			P[1].Go(9.f + 34.f * T, Rate); P[2].Go(1.5f * Hz0, Rate); P[0].Go(Hz0, Rate); const float Loud = T < 0.95f ? std::min(1.f, 0.25f + T) : std::exp(-(T - 0.95f) / 0.06f);
			if (Now(0.95f)) { Drop({ 1760.f, -4.f, 0.35f, 0.35f }); Drop({ 2640.f, -4.f, 0.25f, 0.2f }); }
			return (0.6f * std::sin(base::Tau * P[0].P + 2.2f * P[2].Sin()) * (0.6f + 0.4f * P[1].Sin()) + 0.12f * R[0].Go(N.Next())) * Loud;
		}
		case Kind::Freeze:
		{
			// Ice runs over a window: it crackles, and a cold high note sinks.
			if (Chance(130.f * std::exp(-T * 1.4f))) { Drop({ Rand(3000.f, 9500.f), 0.f, Rand(0.02f, 0.14f), 0.3f * N.Unit() }); }
			if (bFresh) { Drop({ 2637.f, -0.35f, 1.6f, 0.2f }); Drop({ 3951.f, -0.35f, 1.3f, 0.14f }); Drop({ 3322.f, -0.35f, 1.4f, 0.12f }); }
			if (b) { B.Set((5200.f - 2400.f * T) * F, Rate); }
			const float X = N.Next(); return 0.3f * (X - B.Go(X)) * Hit(0.f, 0.09f, 0.3f);
		}
		default: return 0.f;
		}
	}

	struct Caller { float Wait = 0.f, T = 0.f, Sec = 0.1f, From = 0.f, To = 0.f, Gap = 0.f; int Left = 0; bool bOn = false; };

	Kind K = Kind::HeavyRain; float F = 1.f, T = 0.f, Last = -1.f, Rate = 48000.f, Dt = 1.f / 48000.f; int Left = 0, Axle = 0; bool bFresh = true;
	base::Noise N; base::Low A, B; base::Low2 S; base::Ring R[6]; base::Phase P[6]; Ping Pings[20]; Caller Callers[3];
	float E[4] = {}, Due[2] = {}, Is[5] = {}, To[5] = {}, Beat = 1.f, Hz0 = 440.f;
};
} // namespace soundverse::sounds
