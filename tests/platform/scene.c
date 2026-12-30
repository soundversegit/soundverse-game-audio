/* Plays scene.txt through soundverse.h in plain C and writes what is heard. scene <scene.txt> <out.f32> */
#include "../../native/soundverse.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef struct { char name[16]; uint32_t id; } named;
static named names[160]; static int count = 0;
static void put(const char* n, uint32_t id) { if (count < 160) { snprintf(names[count].name, 16, "%s", n); names[count++].id = id; } }
static uint32_t get(const char* n) { for (int i = 0; i < count; ++i) { if (!strcmp(names[i].name, n)) { return names[i].id; } } fprintf(stderr, "no %s\n", n); exit(2); }

int main(int argc, char** argv)
{
	if (argc < 3) { return 2; }
	FILE* in = fopen(argv[1], "r"); FILE* out = fopen(argv[2], "wb"); if (!in || !out) { return 2; }
	sv_engine* e = sv_create(48000.f); static float buf[256]; char line[200]; int block = 0; double worst = 0, all = 0;
	if (!e || sv_version() != SV_VERSION) { return 3; }
	while (fgets(line, sizeof line, in))
	{
		int at = 0, used = 0; char what[16] = "", who[16] = "", kind[24] = ""; float f[9] = { 0 }; int a = 0, b = 0, c = 0;
		if (line[0] == '#' || sscanf(line, "%d %15s %n", &at, what, &used) < 2) { continue; }
		const char* rest = line + used;
		for (; block < at; ++block)
		{
			struct timespec t0, t1; sv_tick(e, 128.f / 48000.f);
			clock_gettime(CLOCK_MONOTONIC, &t0); sv_render(e, buf, 128); clock_gettime(CLOCK_MONOTONIC, &t1);
			const double ms = (double)(t1.tv_sec - t0.tv_sec) * 1e3 + (double)(t1.tv_nsec - t0.tv_nsec) / 1e6; all += ms; if (ms > worst) { worst = ms; }
			fwrite(buf, sizeof(float), 256, out);
		}
		if (!strcmp(what, "end")) { break; }
		if (!strcmp(what, "ears")) { sscanf(rest, "%f %f %f %f %f %f", f, f + 1, f + 2, f + 3, f + 4, f + 5); sv_ears(e, f[0], f[1], f[2], f[3], f[4], f[5], 0, 0, 0); }
		else if (!strcmp(what, "play")) { const int n = sscanf(rest, "%15s %23s %f %f %f %f %f %f %f", who, kind, f, f + 1, f + 2, f + 3, f + 4, f + 5, f + 6); sv_how h; sv_how_default(&h); h.gain = f[0]; if (n >= 9) { h.placed = 1; h.x = f[1]; h.y = f[2]; h.z = f[3]; h.vx = f[4]; h.vy = f[5]; h.vz = f[6]; } put(who, sv_play(e, sv_named(kind), &h)); }
		else if (!strcmp(what, "player")) { sscanf(rest, "%15s %d %d %d", who, &a, &b, &c); const int p = sv_open_player(e); sv_set_player(e, p, a, b, c); put(who, (uint32_t)p); }
		else if (!strcmp(what, "place")) { sscanf(rest, "%15s %f %f %f", who, f, f + 1, f + 2); sv_place_player(e, (int)get(who), f[0], f[1], f[2]); }
		else if (!strcmp(what, "press")) { sscanf(rest, "%15s %d %d %f %f", who, &a, &b, f, f + 1); if (!sv_press(e, (int)get(who), a, b, f[0], f[1])) { return 4; } }
		else if (!strcmp(what, "release")) { sscanf(rest, "%15s %d %f", who, &a, f); sv_release(e, (int)get(who), a, f[0]); }
		else if (!strcmp(what, "bend")) { sscanf(rest, "%15s %f", who, f); sv_bend(e, (int)get(who), f[0]); }
		else if (!strcmp(what, "breath")) { sscanf(rest, "%15s %f", who, f); sv_breath(e, (int)get(who), f[0]); }
		else if (!strcmp(what, "move")) { sscanf(rest, "%15s %f %f %f %f %f %f", who, f, f + 1, f + 2, f + 3, f + 4, f + 5); sv_move(e, get(who), f[0], f[1], f[2], f[3], f[4], f[5]); }
		else if (!strcmp(what, "change")) { sscanf(rest, "%15s %f %f", who, f, f + 1); sv_change(e, get(who), f[0], f[1]); }
		else if (!strcmp(what, "stop")) { sscanf(rest, "%15s %f", who, f); sv_stop(e, get(who), f[0]); }
		else if (!strcmp(what, "volume")) { sscanf(rest, "%d %f", &a, f); sv_volume(e, a, f[0]); }
		else { fprintf(stderr, "what is %s?\n", what); return 5; }
	}
	printf("{\"blocks\":%d,\"lost\":%u,\"mean_ms\":%.4f,\"worst_ms\":%.4f,\"share_of_time\":%.4f}\n", block, sv_lost(e), all / block, worst, all / (block * 128.0 / 48.0));
	sv_destroy(e); fclose(in); fclose(out); return 0;
}
