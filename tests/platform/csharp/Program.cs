// The scene through the C# of the Unity package, without Unity. scene.dll <scene.txt> <out.f32>
using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using Soundverse;

static class Program
{
	static int Main(string[] args)
	{
		var e = new SoundverseEngine(48000f); var names = new Dictionary<string, uint>(); var buf = new float[256]; int block = 0; var bad = new List<string>();
		using (var o = new BinaryWriter(File.Create(args[1])))
			foreach (string line in File.ReadAllLines(args[0]))
			{
				if (line.Length == 0 || line[0] == '#') continue;
				string[] a = line.Split(' ', StringSplitOptions.RemoveEmptyEntries); string what = a[1];
				float F(int i) => float.Parse(a[i], CultureInfo.InvariantCulture); int I(int i) => int.Parse(a[i]); int P() => (int)names[a[2]];
				for (; block < I(0); ++block) { e.Tick(128f / 48000f); if (!e.Render(buf, 128)) return 3; foreach (float x in buf) o.Write(x); }
				if (what == "end") break;
				switch (what)
				{
					case "ears": e.Ears(F(2), F(3), F(4), F(5), F(6), F(7)); break;
					case "play": { How h = How.Default; h.Gain = F(4); if (a.Length > 5) { h = How.At(F(5), F(6), F(7), F(4)); h.Vx = F(8); h.Vy = F(9); h.Vz = F(10); } names[a[2]] = e.Play(a[3], h); break; }
					case "player": names[a[2]] = (uint)e.OpenPlayer(I(3), I(4), I(5)); break;
					case "place": e.PlacePlayer(P(), F(3), F(4), F(5)); break;
					case "press": if (!e.Press(P(), I(3), I(4), F(5), F(6))) return 4; break;
					case "release": e.Release(P(), I(3), F(4)); break;
					case "bend": e.Bend(P(), F(3)); break;
					case "breath": e.Breath(P(), F(3)); break;
					case "move": e.Move(names[a[2]], F(3), F(4), F(5), F(6), F(7), F(8)); break;
					case "change": e.Change(names[a[2]], F(3), F(4)); break;
					case "stop": e.Stop(names[a[2]], F(3)); break;
					case "volume": e.Volume((Bus)I(2), F(3)); break;
					default: throw new Exception("what is " + what);
				}
			}
		int door = e.Make("a heavy wooden door – slams", Kind.Effect, 2f);
		for (int i = 0; i < 5; ++i) { e.Tick(0.1f); foreach (Request q in e.Requests()) { if (q.Path != "/v1/make" || !q.Body.Contains("–")) bad.Add(q.Path + q.Body); e.Answer(q.Id, 402, System.Text.Encoding.UTF8.GetBytes("{\"error\":\"NeedsPlan\",\"message\":\"needs a monthly plan\",\"link\":\"https://platform.soundverse.ai/enterprise-platform/plans\"}")); } }
		if (e.State(door) != MadeState.Locked || !e.Link(door).EndsWith("/plans")) bad.Add("locked: " + e.State(door) + e.Why(door));
		try { e.Play("Dragon"); bad.Add("Dragon is not free"); } catch (ArgumentException x) { if (!x.Message.Contains("API key")) bad.Add(x.Message); }
		if (SoundverseEngine.Instruments.Length != 10 || SoundverseEngine.Sounds.Length != 100) bad.Add("lists");
		uint lost = e.Lost; e.Dispose(); if (e.Render(buf, 128)) bad.Add("renders when closed");
		Console.WriteLine($"blocks {block} lost {lost} bad [{string.Join("; ", bad)}]"); return bad.Count;
	}
}
