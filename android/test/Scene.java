// The scene through Soundverse.java and JNI, then two seconds through the phone's own sound output.   Scene <scene.txt> <out.f32>
import ai.soundverse.gameaudio.Soundverse;
import java.io.*;
import java.nio.*;
import java.nio.file.*;
import java.util.*;

public final class Scene {
	static String[] a; static float f(int i) { return Float.parseFloat(a[i]); } static int n(int i) { return Integer.parseInt(a[i]); }
	public static void main(String[] args) throws Exception {
		List<String> bad = new ArrayList<>(); Map<String, Integer> names = new HashMap<>(); float[] buf = new float[256]; int block = 0; Soundverse s = new Soundverse();
		ByteBuffer out = ByteBuffer.allocate(8 << 20).order(ByteOrder.LITTLE_ENDIAN);
		for (String line : Files.readAllLines(Paths.get(args[0]))) {
			if (line.isEmpty() || line.charAt(0) == '#') continue;
			a = line.trim().split(" +"); for (; block < n(0); ++block) { s.tick(128f / 48000f); s.render(buf, 128); for (float x : buf) out.putFloat(x); }
			if (a[1].equals("end")) break;
			int h = a.length > 2 && names.containsKey(a[2]) ? names.get(a[2]) : 0;
			switch (a[1]) {
				case "ears": s.ears(f(2), f(3), f(4), f(5), f(6), f(7), 0, 0, 0); break;
				case "play": names.put(a[2], a.length > 5 ? s.play(Soundverse.named(a[3]), f(4), 1f, false, f(5), f(6), f(7), f(8), f(9), f(10)) : s.play(a[3], f(4))); break;
				case "player": names.put(a[2], s.openPlayer(n(3), n(4), n(5))); break;
				case "place": s.placePlayer(h, f(3), f(4), f(5)); break;
				case "press": if (!s.press(h, n(3), n(4), f(5), f(6))) bad.add("not pressed"); break;
				case "release": s.release(h, n(3), f(4)); break;
				case "bend": s.bend(h, f(3)); break;
				case "breath": s.breath(h, f(3)); break;
				case "move": s.move(h, f(3), f(4), f(5), f(6), f(7), f(8)); break;
				case "change": s.change(h, f(3), f(4)); break;
				case "stop": s.stop(h, f(3)); break;
				case "volume": s.volume(n(2), f(3)); break;
				default: throw new Exception("what is " + a[1]);
			}
		}
		out.flip(); try (FileOutputStream o = new FileOutputStream(args[1])) { o.getChannel().write(out); }
		int door = s.make(Soundverse.EFFECT, "a heavy wooden door \u2013 slams \uD83D\uDEAA", null, 2f, 1);
		for (int i = 0; i < 5; ++i) { s.tick(0.1f); for (Soundverse.Request q; (q = s.nextRequest()) != null;) { if (!q.path.equals("/v1/make") || !q.body.contains("\uD83D\uDEAA")) bad.add(q.path + q.body); s.answer(q.id, 402, "{\"error\":\"NeedsPlan\",\"message\":\"needs a monthly plan\",\"link\":\"https://platform.soundverse.ai/enterprise-platform/plans\"}".getBytes("UTF-8")); } }
		if (s.state(door) != Soundverse.LOCKED || !s.link(door).endsWith("/plans")) bad.add("locked: " + s.state(door) + s.why(door));
		try { s.play("Dragon", 1f); bad.add("Dragon is not free"); } catch (IllegalArgumentException x) { if (!x.getMessage().contains("API key")) bad.add(x.getMessage()); }
		int lost = s.lost(); s.close(); try { s.tick(0.1f); bad.add("runs when closed"); } catch (IllegalStateException x) { }
		// the speaker: only the sound output calls the engine here, so a peak proves that it does
		Soundverse p = new Soundverse(); boolean on = p.start(); float top = 0f; p.play("Rain", 1f); for (int i = 0; i < 40; ++i) { p.tick(0.05f); Thread.sleep(50); top = Math.max(top, p.peak()); if (i == 20) { p.pause(); on &= p.start(); } }
		p.close(); if (!on) bad.add("no sound output"); else if (top < 0.001f) bad.add("the output never asked");
		System.out.println("blocks " + block + " lost " + lost + " output " + on + " peak " + top + " bad " + bad); System.exit(bad.size());
	}
}
