/* soundverse.h    the Soundverse Game Audio Engine for every language that can call C: C, C#, Swift, Kotlin, Rust, JavaScript
 *                 through WebAssembly. The same few calls on every platform, over the same engine.
 *
 *                 Two threads. The SOUND thread calls sv_render or sv_render_split and nothing else; they never allocate, lock
 *                 or wait. Everything else belongs to one thread of yours, the GAME thread.
 *
 *                 Places are in metres. Which way the axes point is up to you: the engine only wants to know where the listener is
 *                 and which way its right ear points.
 *
 *                 This interface only grows. A struct begins with its own size, so an older game keeps working with a newer library. */
#ifndef SOUNDVERSE_H
#define SOUNDVERSE_H

#include <stdint.h>

#if defined(SV_STATIC)
	#define SV_API
#elif defined(_WIN32)
	#if defined(SV_BUILD)
		#define SV_API __declspec(dllexport)
	#else
		#define SV_API __declspec(dllimport)
	#endif
#else
	#define SV_API __attribute__((visibility("default")))
#endif

#ifdef __cplusplus
extern "C" {
#endif

#define SV_VERSION 1

typedef struct sv_engine sv_engine;
typedef uint32_t sv_handle;      /* one sound that is playing; 0 = none */

enum { SV_BUS_WORLD, SV_BUS_MUSIC, SV_BUS_EFFECTS, SV_BUS_SPEECH };
enum { SV_EFFECT, SV_MUSIC, SV_SONG };                                              /* what sv_make makes */
enum { SV_NONE, SV_WAITING, SV_READY, SV_FAILED, SV_LOCKED };                       /* how far it is; LOCKED: a key or a monthly plan is missing */

/* How a sound is played. Fill it with sv_how_default, then change what you want. */
typedef struct sv_how
{
	uint32_t size;                /* sizeof(sv_how) */
	float gain, pan, pitch;       /* 1, 0, 1 */
	float delay, fade_in;         /* seconds */
	int32_t loop, bus, placed;    /* placed: it comes from x y z; otherwise it is simply there, at pan */
	float x, y, z;                /* metres */
	float vx, vy, vz;             /* metres a second */
	float near_m, far_m;          /* full loudness up to near_m, nothing from far_m on */
} sv_how;

SV_API int32_t sv_version(void);
SV_API sv_engine* sv_create(float rate);      /* the rate of the sound card: 48000 is what the instruments are tuned at. 0 = no memory */
SV_API void sv_destroy(sv_engine*);           /* only when no thread renders any more */

/* ---- the sound thread */
SV_API void sv_render(sv_engine*, float* stereo, int32_t frames);                      /* left, right, left, right ... */
SV_API void sv_render_split(sv_engine*, float* left, float* right, int32_t frames);    /* the browser and most of Apple want them apart */

/* ---- the game thread */
SV_API void sv_tick(sv_engine*, float seconds);      /* once a frame: the time since the last one */
SV_API void sv_ears(sv_engine*, float x, float y, float z, float right_x, float right_y, float right_z, float vx, float vy, float vz);
SV_API void sv_volume(sv_engine*, int32_t bus, float gain);

/* the free sounds, and recordings of your own */
SV_API int32_t sv_sound_count(void);
SV_API const char* sv_sound_name(int32_t sound);
SV_API int32_t sv_named(const char* name);           /* -1 = not one of the free ones */
SV_API const char* sv_why(const char* name);         /* "" for a free one, otherwise what it takes, in words you can show */
SV_API int32_t sv_add_wav(sv_engine*, const uint8_t* bytes, uint32_t size);      /* the number for sv_play, -1 = not a WAV it can read */
SV_API int32_t sv_add_pcm(sv_engine*, const int16_t* data, int32_t frames, int32_t channels, float rate);
SV_API void sv_how_default(sv_how*);
SV_API sv_handle sv_play(sv_engine*, int32_t sound, const sv_how* how);          /* how may be 0 */
SV_API int32_t sv_is_playing(const sv_engine*, sv_handle);
SV_API void sv_move(sv_engine*, sv_handle, float x, float y, float z, float vx, float vy, float vz);
SV_API void sv_change(sv_engine*, sv_handle, float gain, float pitch);
SV_API void sv_stop(sv_engine*, sv_handle, float fade_seconds);

/* instruments: a player is a pair of hands */
SV_API int32_t sv_instrument_count(void);
SV_API const char* sv_instrument_name(int32_t instrument);
SV_API int32_t sv_scale_count(void);
SV_API const char* sv_scale_name(int32_t scale);
SV_API int32_t sv_note(int32_t instrument, int32_t root, int32_t scale, int32_t octave, int32_t degree);      /* a step of the scale as a midi note the instrument can play */
SV_API int32_t sv_open_player(sv_engine*);           /* -1 = all are taken. It allocates: open players while loading */
SV_API void sv_set_player(sv_engine*, int32_t player, int32_t instrument, int32_t root, int32_t scale);      /* root 0 = C ... 11 = B */
SV_API void sv_place_player(sv_engine*, int32_t player, float x, float y, float z);
SV_API int32_t sv_press(sv_engine*, int32_t player, int32_t key, int32_t midi, float strength, float delay);      /* key: any number 0..99 of yours, to let go of it later */
SV_API void sv_release(sv_engine*, int32_t player, int32_t key, float delay);
SV_API void sv_bend(sv_engine*, int32_t player, float semitones);      /* -7 .. 7 */
SV_API void sv_breath(sv_engine*, int32_t player, float amount);       /* 0 .. 1, bowed and blown ones */
SV_API void sv_pedal(sv_engine*, int32_t player, int32_t down);
SV_API void sv_close_player(sv_engine*, int32_t player, float ring_seconds);

/* sounds made to order by Soundverse. This library never touches a network and never sees a key: it tells you what to ask YOUR
 * relay (tools/relay.py), and you bring the answer. After every sv_tick:
 *     while ((id = sv_next_request(e))) { send sv_request_method + your relay's address + sv_request_path + sv_request_body }
 * and when an answer comes, on the game thread: sv_answer(e, id, http_status, bytes, size), status 0 = no answer. */
SV_API int32_t sv_make(sv_engine*, int32_t kind, const char* text, const char* lyrics, float seconds, int32_t variant);      /* its number at once; lyrics 0 unless it is a song */
SV_API int32_t sv_made_state(const sv_engine*, int32_t made);
SV_API const char* sv_made_why(const sv_engine*, int32_t made);
SV_API const char* sv_made_link(const sv_engine*, int32_t made);      /* LOCKED: the page where that changes */
SV_API sv_handle sv_play_made(sv_engine*, int32_t made, const sv_how* how, int32_t stand_in);      /* the stand-in (a sound) if it isn't here yet, -1 = none */
SV_API uint32_t sv_next_request(sv_engine*);      /* 0 = nothing to ask. What the next three say is good until the next call */
SV_API const char* sv_request_method(const sv_engine*);
SV_API const char* sv_request_path(const sv_engine*);
SV_API const char* sv_request_body(const sv_engine*);
SV_API void sv_answer(sv_engine*, uint32_t request, int32_t status, const uint8_t* body, uint32_t size);

/* how it is doing */
SV_API int32_t sv_sounding(const sv_engine*);
SV_API int32_t sv_players(const sv_engine*);
SV_API uint32_t sv_lost(const sv_engine*);        /* sounds that found no room */
SV_API float sv_peak(const sv_engine*);

/* memory for callers that have none of their own in here (JavaScript) */
SV_API void* sv_alloc(uint32_t bytes);
SV_API void sv_free(void*);

#ifdef __cplusplus
}
#endif
#endif
