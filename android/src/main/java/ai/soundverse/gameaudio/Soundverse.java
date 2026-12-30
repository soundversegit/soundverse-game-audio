// The engine for Android and Quest apps, in Java so that Kotlin and Java games both use it as it is.
//     Soundverse sound = new Soundverse(); sound.start();
//     sound.play("Crash", 6f, 3f, 0f, 1f);
// render belongs to a sound thread of yours, if you don't call start(). Everything else belongs to one thread.
package ai.soundverse.gameaudio;

import java.nio.charset.StandardCharsets;

public final class Soundverse implements AutoCloseable {
	public static final int WORLD = 0, MUSIC = 1, EFFECTS = 2, SPEECH = 3;
	public static final int EFFECT = 0, A_MUSIC = 1, SONG = 2;
	public static final int NONE = 0, WAITING = 1, READY = 2, FAILED = 3, LOCKED = 4;

	/** One question for your relay. Send it off the game thread, then call answer with the id on the game thread. */
	public static final class Request { public final int id; public final String method, path, body; Request(int i, String m, String p, String b) { id = i; method = m; path = p; body = b; } }

	static { String own = System.getProperty("soundverse.library"); if (own != null) System.load(own); else System.loadLibrary("soundverse"); }

	private long e;
	public Soundverse() { this(48000f); }
	public Soundverse(float rate) { if (version() != 1) throw new IllegalStateException("this soundverse library belongs to another version"); e = create(rate); if (e == 0) throw new OutOfMemoryError(); }
	private long e() { if (e == 0) throw new IllegalStateException("closed"); return e; }
	/** Stops the sound first, then lets go of the engine. */
	@Override public void close() { if (e != 0) { long was = e; e = 0; destroy(was); } }

	/** Plays through the phone or the headset. True once it runs. Call pause in onPause and start in onResume. */
	public boolean start() { return start(e()); }
	public void pause() { stop(e()); }
	/** Left, right, left, right ... for a game that mixes its own sound. Not together with start(). */
	public void render(float[] stereo, int frames) { if (stereo.length < 2 * frames) throw new IllegalArgumentException("too small"); render(e(), stereo, frames); }

	public void tick(float seconds) { tick(e(), seconds); }
	public void ears(float x, float y, float z, float rightX, float rightY, float rightZ, float vx, float vy, float vz) { ears(e(), x, y, z, rightX, rightY, rightZ, vx, vy, vz); }
	public void volume(int bus, float gain) { volume(e(), bus, gain); }

	public static String[] instruments() { return list(0); }
	public static String[] sounds() { return list(1); }
	public static String[] scales() { return list(2); }
	private static String[] list(int what) { String[] a = new String[count(what)]; for (int i = 0; i < a.length; ++i) a[i] = text(name(what, i)); return a; }
	/** The number of a free sound. Any other name throws, and says what it takes. */
	public static int named(String name) { int i = named(bytes(name)); if (i < 0) throw new IllegalArgumentException(name + " " + text(why(bytes(name)))); return i; }

	/** The number of a recording of your own, -1 = not a WAV it can read. */
	public int add(byte[] wav) { return addWav(e(), wav); }
	public int play(String sound, float gain) { return play(named(sound), gain, 1f, false); }
	public int play(String sound, float x, float y, float z, float gain) { return play(named(sound), gain, 1f, false, x, y, z, 0f, 0f, 0f); }
	/** Simply there. */
	public int play(int sound, float gain, float pitch, boolean loop) { return play(e(), sound, gain, pitch, loop, false, 0f, 0f, 0f, 0f, 0f, 0f); }
	/** Coming from a place, in metres, with its speed. */
	public int play(int sound, float gain, float pitch, boolean loop, float x, float y, float z, float vx, float vy, float vz) { return play(e(), sound, gain, pitch, loop, true, x, y, z, vx, vy, vz); }
	public boolean isPlaying(int h) { return isPlaying(e(), h); }
	public void move(int h, float x, float y, float z, float vx, float vy, float vz) { move(e(), h, x, y, z, vx, vy, vz); }
	public void change(int h, float gain, float pitch) { change(e(), h, gain, pitch); }
	public void stop(int h, float fade) { stopSound(e(), h, fade); }

	/** A step of the scale as a midi note this instrument can play. Root 0 = C ... 11 = B. */
	public static native int note(int instrument, int root, int scale, int octave, int degree);
	/** A pair of hands, -1 = all are taken. Open them while loading. */
	public int openPlayer(int instrument, int root, int scale) { int p = openPlayer(e()); if (p >= 0) setPlayer(e(), p, instrument, root, scale); return p; }
	public void setPlayer(int player, int instrument, int root, int scale) { setPlayer(e(), player, instrument, root, scale); }
	public void placePlayer(int player, float x, float y, float z) { placePlayer(e(), player, x, y, z); }
	public boolean press(int player, int key, int midi, float strength, float delay) { return press(e(), player, key, midi, strength, delay); }
	public void release(int player, int key, float delay) { release(e(), player, key, delay); }
	public void bend(int player, float semitones) { hands(e(), player, 0, semitones); }
	public void breath(int player, float amount) { hands(e(), player, 1, amount); }
	public void pedal(int player, boolean down) { hands(e(), player, 2, down ? 1f : 0f); }
	public void closePlayer(int player, float ring) { hands(e(), player, 3, ring); }

	/** A sound made to order by Soundverse, through your relay. Ask early, play later. lyrics null unless it is a song. */
	public int make(int kind, String text, String lyrics, float seconds, int variant) { return make(e(), kind, bytes(text), lyrics == null ? null : bytes(lyrics), seconds, variant); }
	public int state(int made) { return state(e(), made); }
	public String why(int made) { return text(words(e(), 0, made)); }
	public String link(int made) { return text(words(e(), 1, made)); }
	/** The made sound if it is here, or else the stand-in, a sound of the engine (-1 = none). */
	public int playMade(int made, float gain, int standIn) { return playMade(e(), made, gain, standIn); }
	/** What to ask your relay now, null = nothing. After every tick, until it says null. */
	public Request nextRequest() { int id = nextRequest(e()); return id == 0 ? null : new Request(id, text(words(e, 2, 0)), text(words(e, 3, 0)), text(words(e, 4, 0))); }
	/** Status 0 = no answer. */
	public void answer(int request, int status, byte[] body) { answer(e(), request, status, body == null ? new byte[0] : body); }

	/** Sounds that found no room. */
	public int lost() { return lost(e()); }
	public float peak() { return peak(e()); }

	private static byte[] bytes(String s) { return (s + "\0").getBytes(StandardCharsets.UTF_8); }
	private static String text(byte[] b) { return new String(b, StandardCharsets.UTF_8); }
	private static native int version();
	private static native long create(float rate);
	private static native void destroy(long e);
	private static native boolean start(long e);
	private static native void stop(long e);
	private static native void render(long e, float[] stereo, int frames);
	private static native void tick(long e, float seconds);
	private static native void ears(long e, float x, float y, float z, float rx, float ry, float rz, float vx, float vy, float vz);
	private static native void volume(long e, int bus, float gain);
	private static native int count(int what);
	private static native byte[] name(int what, int i);
	private static native int named(byte[] name);
	private static native byte[] why(byte[] name);
	private static native int addWav(long e, byte[] wav);
	private static native int play(long e, int sound, float gain, float pitch, boolean loop, boolean placed, float x, float y, float z, float vx, float vy, float vz);
	private static native boolean isPlaying(long e, int h);
	private static native void move(long e, int h, float x, float y, float z, float vx, float vy, float vz);
	private static native void change(long e, int h, float gain, float pitch);
	private static native void stopSound(long e, int h, float fade);
	private static native int openPlayer(long e);
	private static native void setPlayer(long e, int p, int instrument, int root, int scale);
	private static native void placePlayer(long e, int p, float x, float y, float z);
	private static native boolean press(long e, int p, int key, int midi, float strength, float delay);
	private static native void release(long e, int p, int key, float delay);
	private static native void hands(long e, int p, int what, float v);
	private static native int make(long e, int kind, byte[] text, byte[] lyrics, float seconds, int variant);
	private static native int state(long e, int made);
	private static native byte[] words(long e, int what, int made);
	private static native int playMade(long e, int made, float gain, int standIn);
	private static native int nextRequest(long e);
	private static native void answer(long e, int request, int status, byte[] body);
	private static native int lost(long e);
	private static native float peak(long e);
}
