// The engine in C#, without Unity: Unity's component sits on it, and so can Godot, MonoGame or a server.
// Render is for the sound thread. Everything else belongs to one thread of yours.
using System;
using System.Collections.Generic;
using System.Threading;

namespace Soundverse
{
	/// <summary>One question for your relay. Send it, then call SoundverseEngine.Answer with the Id.</summary>
	public struct Request { public uint Id; public string Method, Path, Body; }

	public sealed class SoundverseEngine : IDisposable
	{
		IntPtr e; int busy; volatile bool closed;
		public static readonly string[] Instruments = List(Native.sv_instrument_count(), Native.sv_instrument_name);
		public static readonly string[] Sounds = List(Native.sv_sound_count(), Native.sv_sound_name);
		public static readonly string[] Scales = List(Native.sv_scale_count(), Native.sv_scale_name);
		static string[] List(int count, Func<int, IntPtr> name) { var a = new string[count]; for (int i = 0; i < count; ++i) a[i] = Native.Text(name(i)); return a; }

		public SoundverseEngine(float rate)
		{
			if (Native.sv_version() != 1) throw new InvalidOperationException("this soundverse library belongs to another version");
			e = Native.sv_create(rate); if (e == IntPtr.Zero) throw new OutOfMemoryException();
		}
		/// <summary>Waits for the sound thread to leave the engine, then lets go of it.</summary>
		public void Dispose()
		{
			if (closed) return;
			closed = true; Thread.MemoryBarrier();
			while (Volatile.Read(ref busy) != 0) Thread.Yield();
			Native.sv_destroy(e); e = IntPtr.Zero;
		}

		/// <summary>On the sound thread: left, right, left, right ... False, and nothing written, when the engine is closed.</summary>
		public bool Render(float[] stereo, int frames)
		{
			Interlocked.Exchange(ref busy, 1);
			try { if (closed || stereo.Length < 2 * frames) return false; Native.sv_render(e, stereo, frames); return true; }
			finally { Volatile.Write(ref busy, 0); }
		}

		public void Tick(float seconds) => Native.sv_tick(e, seconds);
		public void Ears(float x, float y, float z, float rightX, float rightY, float rightZ, float vx = 0, float vy = 0, float vz = 0) => Native.sv_ears(e, x, y, z, rightX, rightY, rightZ, vx, vy, vz);
		public void Volume(Bus bus, float gain) => Native.sv_volume(e, (int)bus, gain);

		/// <summary>The number of one of the hundred free sounds: Rain, Thunder, Footstep, Explosion, Coin ... (docs/game-engine.md lists them). Any other name throws, and says what it takes.</summary>
		public static int Named(string name) { int i = Native.sv_named(Native.Text(name)); return i >= 0 ? i : throw new ArgumentException(name + " " + Native.Text(Native.sv_why(Native.Text(name)))); }
		public int AddWav(byte[] file) => Native.sv_add_wav(e, file, (uint)file.Length);
		public int AddPcm(short[] data, int channels, float rate) => Native.sv_add_pcm(e, data, data.Length / channels, channels, rate);
		public uint Play(string sound) => Play(Named(sound), How.Default);
		public uint Play(string sound, How how) => Play(Named(sound), how);
		public uint Play(int sound, How how) => Native.sv_play(e, sound, ref how);
		public bool IsPlaying(uint sound) => Native.sv_is_playing(e, sound) != 0;
		public void Move(uint sound, float x, float y, float z, float vx = 0, float vy = 0, float vz = 0) => Native.sv_move(e, sound, x, y, z, vx, vy, vz);
		public void Change(uint sound, float gain, float pitch = 1f) => Native.sv_change(e, sound, gain, pitch);
		public void Stop(uint sound, float fade = 0.02f) => Native.sv_stop(e, sound, fade);

		/// <summary>A step of the scale as a midi note this instrument can play. Root 0 = C ... 11 = B.</summary>
		public static int Note(int instrument, int root, int scale, int octave, int degree) => Native.sv_note(instrument, root, scale, octave, degree);
		/// <summary>A pair of hands; -1 = all are taken. Open them while loading.</summary>
		public int OpenPlayer(int instrument, int root = 0, int scale = 0) { int p = Native.sv_open_player(e); if (p >= 0) SetPlayer(p, instrument, root, scale); return p; }
		public void SetPlayer(int player, int instrument, int root = 0, int scale = 0) => Native.sv_set_player(e, player, instrument, root, scale);
		public void PlacePlayer(int player, float x, float y, float z) => Native.sv_place_player(e, player, x, y, z);
		public bool Press(int player, int key, int midi, float strength = 0.8f, float delay = 0f) => Native.sv_press(e, player, key, midi, strength, delay) != 0;
		public void Release(int player, int key, float delay = 0f) => Native.sv_release(e, player, key, delay);
		public void Bend(int player, float semitones) => Native.sv_bend(e, player, semitones);
		public void Breath(int player, float amount) => Native.sv_breath(e, player, amount);
		public void Pedal(int player, bool down) => Native.sv_pedal(e, player, down ? 1 : 0);
		public void ClosePlayer(int player, float ring = 6f) => Native.sv_close_player(e, player, ring);

		/// <summary>A sound made to order by Soundverse, through your relay. Ask early, play later. -1 = nothing to make.</summary>
		public int Make(string text, Kind kind = Kind.Effect, float seconds = 0f, string lyrics = null, int variant = 1) => Native.sv_make(e, (int)kind, Native.Text(text), Native.Text(lyrics), seconds, variant);
		public MadeState State(int made) => (MadeState)Native.sv_made_state(e, made);
		public string Why(int made) => Native.Text(Native.sv_made_why(e, made));
		public string Link(int made) => Native.Text(Native.sv_made_link(e, made));
		/// <summary>The made sound if it is here, or else the stand-in, a sound of the engine (-1 = none).</summary>
		public uint PlayMade(int made, How how, int standIn = -1) => Native.sv_play_made(e, made, ref how, standIn);
		/// <summary>What to ask your relay now. After every Tick.</summary>
		public IEnumerable<Request> Requests() { for (uint id; (id = Native.sv_next_request(e)) != 0;) yield return new Request { Id = id, Method = Native.Text(Native.sv_request_method(e)), Path = Native.Text(Native.sv_request_path(e)), Body = Native.Text(Native.sv_request_body(e)) }; }
		public void Answer(uint request, int status, byte[] body) => Native.sv_answer(e, request, status, body, (uint)(body?.Length ?? 0));

		public uint Lost => Native.sv_lost(e);
		public float Peak => Native.sv_peak(e);
	}
}
