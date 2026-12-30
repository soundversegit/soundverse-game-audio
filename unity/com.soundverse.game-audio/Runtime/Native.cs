// soundverse.h, call for call. Games use SoundverseEngine or the SoundverseAudio component instead.
using System;
using System.Runtime.InteropServices;

namespace Soundverse
{
	/// <summary>How a sound is played: sv_how in soundverse.h. Start from How.Default.</summary>
	[StructLayout(LayoutKind.Sequential)]
	public struct How
	{
		internal uint Size;
		public float Gain, Pan, Pitch, Delay, FadeIn;
		internal int LoopFlag;
		public Bus Bus;
		internal int PlacedFlag;
		public float X, Y, Z, Vx, Vy, Vz;
		public float Near, Far;

		public bool Loop { get => LoopFlag != 0; set => LoopFlag = value ? 1 : 0; }
		public bool Placed { get => PlacedFlag != 0; set => PlacedFlag = value ? 1 : 0; }
		public static How Default { get { Native.sv_how_default(out How h); return h; } }
		/// <summary>Coming from this place, in metres.</summary>
		public static How At(float x, float y, float z, float gain = 1f) { How h = Default; h.Gain = gain; h.Placed = true; h.X = x; h.Y = y; h.Z = z; return h; }
	}
	public enum Bus { World, Music, Effects, Speech }
	public enum Kind { Effect, Music, Song }
	public enum MadeState { None, Waiting, Ready, Failed, Locked }

	internal static class Native
	{
#if (UNITY_IOS || UNITY_TVOS || UNITY_VISIONOS || UNITY_WEBGL) && !UNITY_EDITOR
		const string Lib = "__Internal";
#else
		const string Lib = "soundverse";
#endif
		[DllImport(Lib)] internal static extern int sv_version();
		[DllImport(Lib)] internal static extern IntPtr sv_create(float rate);
		[DllImport(Lib)] internal static extern void sv_destroy(IntPtr e);
		[DllImport(Lib)] internal static extern void sv_render(IntPtr e, [In, Out] float[] stereo, int frames);
		[DllImport(Lib)] internal static extern void sv_tick(IntPtr e, float seconds);
		[DllImport(Lib)] internal static extern void sv_ears(IntPtr e, float x, float y, float z, float rx, float ry, float rz, float vx, float vy, float vz);
		[DllImport(Lib)] internal static extern void sv_volume(IntPtr e, int bus, float gain);
		[DllImport(Lib)] internal static extern int sv_sound_count();
		[DllImport(Lib)] internal static extern IntPtr sv_sound_name(int i);
		[DllImport(Lib)] internal static extern int sv_named(byte[] name);
		[DllImport(Lib)] internal static extern IntPtr sv_why(byte[] name);
		[DllImport(Lib)] internal static extern int sv_add_wav(IntPtr e, byte[] bytes, uint size);
		[DllImport(Lib)] internal static extern int sv_add_pcm(IntPtr e, short[] data, int frames, int channels, float rate);
		[DllImport(Lib)] internal static extern void sv_how_default(out How how);
		[DllImport(Lib)] internal static extern uint sv_play(IntPtr e, int sound, ref How how);
		[DllImport(Lib)] internal static extern int sv_is_playing(IntPtr e, uint h);
		[DllImport(Lib)] internal static extern void sv_move(IntPtr e, uint h, float x, float y, float z, float vx, float vy, float vz);
		[DllImport(Lib)] internal static extern void sv_change(IntPtr e, uint h, float gain, float pitch);
		[DllImport(Lib)] internal static extern void sv_stop(IntPtr e, uint h, float fade);
		[DllImport(Lib)] internal static extern int sv_instrument_count();
		[DllImport(Lib)] internal static extern IntPtr sv_instrument_name(int i);
		[DllImport(Lib)] internal static extern int sv_scale_count();
		[DllImport(Lib)] internal static extern IntPtr sv_scale_name(int i);
		[DllImport(Lib)] internal static extern int sv_note(int instrument, int root, int scale, int octave, int degree);
		[DllImport(Lib)] internal static extern int sv_open_player(IntPtr e);
		[DllImport(Lib)] internal static extern void sv_set_player(IntPtr e, int p, int instrument, int root, int scale);
		[DllImport(Lib)] internal static extern void sv_place_player(IntPtr e, int p, float x, float y, float z);
		[DllImport(Lib)] internal static extern int sv_press(IntPtr e, int p, int key, int midi, float strength, float delay);
		[DllImport(Lib)] internal static extern void sv_release(IntPtr e, int p, int key, float delay);
		[DllImport(Lib)] internal static extern void sv_bend(IntPtr e, int p, float semitones);
		[DllImport(Lib)] internal static extern void sv_breath(IntPtr e, int p, float amount);
		[DllImport(Lib)] internal static extern void sv_pedal(IntPtr e, int p, int down);
		[DllImport(Lib)] internal static extern void sv_close_player(IntPtr e, int p, float ring);
		[DllImport(Lib)] internal static extern int sv_make(IntPtr e, int kind, byte[] text, byte[] lyrics, float seconds, int variant);
		[DllImport(Lib)] internal static extern int sv_made_state(IntPtr e, int made);
		[DllImport(Lib)] internal static extern IntPtr sv_made_why(IntPtr e, int made);
		[DllImport(Lib)] internal static extern IntPtr sv_made_link(IntPtr e, int made);
		[DllImport(Lib)] internal static extern uint sv_play_made(IntPtr e, int made, ref How how, int standIn);
		[DllImport(Lib)] internal static extern uint sv_next_request(IntPtr e);
		[DllImport(Lib)] internal static extern IntPtr sv_request_method(IntPtr e);
		[DllImport(Lib)] internal static extern IntPtr sv_request_path(IntPtr e);
		[DllImport(Lib)] internal static extern IntPtr sv_request_body(IntPtr e);
		[DllImport(Lib)] internal static extern void sv_answer(IntPtr e, uint request, int status, byte[] body, uint size);
		[DllImport(Lib)] internal static extern uint sv_lost(IntPtr e);
		[DllImport(Lib)] internal static extern float sv_peak(IntPtr e);

		internal static byte[] Text(string s) => s == null ? null : System.Text.Encoding.UTF8.GetBytes(s + "\0");
		internal static string Text(IntPtr p) => Marshal.PtrToStringUTF8(p) ?? "";
	}
}
