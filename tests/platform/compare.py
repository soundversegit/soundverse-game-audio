"""compare.py reference.f32 other.f32 ...: is it the same sound? Reports how far below the reference the difference lies."""
import array, math, sys

def read(p):
    a = array.array("f"); a.frombytes(open(p, "rb").read()); return a

ref, bad = read(sys.argv[1]), 0
rms = lambda v: math.sqrt(sum(x * x for x in v) / max(1, len(v)))
loud = rms(ref)
print(f"reference: {len(ref) // 2} frames, rms {loud:.4f}, peak {max(map(abs, ref)):.3f}")
for p in sys.argv[2:]:
    v = read(p)
    if len(v) != len(ref) or not all(map(math.isfinite, v)):
        print(f"BAD  {p}: {len(v) // 2} frames, or not a number"); bad += 1; continue
    off = rms([a - b for a, b in zip(ref, v)]); db = 20 * math.log10(max(off, 1e-12) / loud)
    ok = db < -50; bad += not ok
    print(f"{'ok  ' if ok else 'BAD '} {p}: difference {db:.1f} dB")
sys.exit(bad)
