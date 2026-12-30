// Soundverse.java, call for call, and the way to the speaker (AAudio). The callback only renders: no lock, no memory, no Java.
#include "soundverse.h"
#include <aaudio/AAudio.h>
#include <jni.h>
#include <atomic>
#include <cstring>
#include <mutex>
#include <new>
#include <thread>
#include <vector>

namespace {
struct Box
{
	sv_engine* E = nullptr; float Rate = 48000.f; AAudioStream* S = nullptr; bool Wanted = false;
	std::mutex Door;                    // the stream: the game thread and the one that opens it again. Never the sound thread
	std::thread Again; std::atomic<bool> Gone{false};
};
aaudio_data_callback_result_t Sound(AAudioStream*, void* B, void* Out, int32_t Frames) { sv_render(static_cast<Box*>(B)->E, static_cast<float*>(Out), Frames); return AAUDIO_CALLBACK_RESULT_CONTINUE; }
void Close(Box* B) { if (B->S) { AAudioStream_requestStop(B->S); AAudioStream_close(B->S); B->S = nullptr; } }
bool Open(Box* B);
// Headphones in or out: this stream is over. It may not be closed from in here, so another thread does it.
void Trouble(AAudioStream*, void* P, aaudio_result_t)
{
	Box* B = static_cast<Box*>(P); if (B->Gone.exchange(true)) return;
	if (B->Again.joinable()) B->Again.join();      // the one before has ended: Gone was false
	B->Again = std::thread([B] { { std::lock_guard<std::mutex> L(B->Door); if (B->Wanted) { Close(B); Open(B); } } B->Gone = false; });
}
bool Open(Box* B)
{
	AAudioStreamBuilder* Q = nullptr; if (AAudio_createStreamBuilder(&Q) != AAUDIO_OK) return false;
	AAudioStreamBuilder_setFormat(Q, AAUDIO_FORMAT_PCM_FLOAT); AAudioStreamBuilder_setChannelCount(Q, 2); AAudioStreamBuilder_setSampleRate(Q, int32_t(B->Rate));
	AAudioStreamBuilder_setPerformanceMode(Q, AAUDIO_PERFORMANCE_MODE_LOW_LATENCY); AAudioStreamBuilder_setSharingMode(Q, AAUDIO_SHARING_MODE_SHARED);
	AAudioStreamBuilder_setDataCallback(Q, Sound, B); AAudioStreamBuilder_setErrorCallback(Q, Trouble, B);
	aaudio_result_t R = AAudioStreamBuilder_openStream(Q, &B->S); AAudioStreamBuilder_delete(Q);
	if (R != AAUDIO_OK) { B->S = nullptr; return false; }
	AAudioStream_setBufferSizeInFrames(B->S, 2 * AAudioStream_getFramesPerBurst(B->S));
	if (AAudioStream_requestStart(B->S) != AAUDIO_OK) { Close(B); return false; }
	return true;
}
Box* B(jlong P) { return reinterpret_cast<Box*>(P); }
sv_engine* E(jlong P) { return B(P)->E; }
jbyteArray Text(JNIEnv* J, const char* S) { jsize N = jsize(std::strlen(S)); jbyteArray A = J->NewByteArray(N); if (A) J->SetByteArrayRegion(A, 0, N, reinterpret_cast<const jbyte*>(S)); return A; }
struct Bytes      // a copy: these are never big enough to matter, and nothing stays pinned
{
	std::vector<uint8_t> V; bool Is;
	Bytes(JNIEnv* J, jbyteArray A) : Is(A != nullptr) { if (A) { V.resize(size_t(J->GetArrayLength(A))); J->GetByteArrayRegion(A, 0, jsize(V.size()), reinterpret_cast<jbyte*>(V.data())); } }
	const char* Str() const { return Is ? reinterpret_cast<const char*>(V.data()) : nullptr; }
};
}

#define SVJ(R, N) extern "C" JNIEXPORT R JNICALL Java_ai_soundverse_gameaudio_Soundverse_##N
SVJ(jint, version)(JNIEnv*, jclass) { return sv_version(); }
SVJ(jlong, create)(JNIEnv*, jclass, jfloat Rate) { Box* X = new (std::nothrow) Box; if (!X) return 0; X->Rate = Rate; X->E = sv_create(Rate); if (!X->E) { delete X; return 0; } return reinterpret_cast<jlong>(X); }
SVJ(void, stop)(JNIEnv*, jclass, jlong P) { std::lock_guard<std::mutex> L(B(P)->Door); B(P)->Wanted = false; Close(B(P)); }
SVJ(void, destroy)(JNIEnv*, jclass, jlong P)
{
	Box* X = B(P); { std::lock_guard<std::mutex> L(X->Door); X->Wanted = false; Close(X); }
	if (X->Again.joinable()) X->Again.join();
	sv_destroy(X->E); delete X;
}
SVJ(jboolean, start__J)(JNIEnv*, jclass, jlong P) { std::lock_guard<std::mutex> L(B(P)->Door); B(P)->Wanted = true; return B(P)->S || Open(B(P)); }
SVJ(void, render__J_3FI)(JNIEnv* J, jclass, jlong P, jfloatArray A, jint N) { if (float* F = static_cast<float*>(J->GetPrimitiveArrayCritical(A, nullptr))) { sv_render(E(P), F, N); J->ReleasePrimitiveArrayCritical(A, F, 0); } }
SVJ(void, tick__JF)(JNIEnv*, jclass, jlong P, jfloat S) { sv_tick(E(P), S); }
SVJ(void, ears__JFFFFFFFFF)(JNIEnv*, jclass, jlong P, jfloat X, jfloat Y, jfloat Z, jfloat RX, jfloat RY, jfloat RZ, jfloat VX, jfloat VY, jfloat VZ) { sv_ears(E(P), X, Y, Z, RX, RY, RZ, VX, VY, VZ); }
SVJ(void, volume__JIF)(JNIEnv*, jclass, jlong P, jint Bus, jfloat G) { sv_volume(E(P), Bus, G); }
SVJ(jint, count)(JNIEnv*, jclass, jint W) { return W == 0 ? sv_instrument_count() : W == 1 ? sv_sound_count() : sv_scale_count(); }
SVJ(jbyteArray, name)(JNIEnv* J, jclass, jint W, jint I) { return Text(J, W == 0 ? sv_instrument_name(I) : W == 1 ? sv_sound_name(I) : sv_scale_name(I)); }
SVJ(jint, named___3B)(JNIEnv* J, jclass, jbyteArray N) { return sv_named(Bytes(J, N).Str()); }
SVJ(jbyteArray, why___3B)(JNIEnv* J, jclass, jbyteArray N) { return Text(J, sv_why(Bytes(J, N).Str())); }
SVJ(jint, addWav)(JNIEnv* J, jclass, jlong P, jbyteArray W) { Bytes X(J, W); return sv_add_wav(E(P), X.V.data(), uint32_t(X.V.size())); }
SVJ(jint, play__JIFFZZFFFFFF)(JNIEnv*, jclass, jlong P, jint S, jfloat G, jfloat Pitch, jboolean Loop, jboolean Placed, jfloat X, jfloat Y, jfloat Z, jfloat VX, jfloat VY, jfloat VZ)
{ sv_how H; sv_how_default(&H); H.gain = G; H.pitch = Pitch; H.loop = Loop; H.placed = Placed; H.x = X; H.y = Y; H.z = Z; H.vx = VX; H.vy = VY; H.vz = VZ; return jint(sv_play(E(P), S, &H)); }
SVJ(jboolean, isPlaying__JI)(JNIEnv*, jclass, jlong P, jint H) { return sv_is_playing(E(P), sv_handle(H)) != 0; }
SVJ(void, move__JIFFFFFF)(JNIEnv*, jclass, jlong P, jint H, jfloat X, jfloat Y, jfloat Z, jfloat VX, jfloat VY, jfloat VZ) { sv_move(E(P), sv_handle(H), X, Y, Z, VX, VY, VZ); }
SVJ(void, change__JIFF)(JNIEnv*, jclass, jlong P, jint H, jfloat G, jfloat Pitch) { sv_change(E(P), sv_handle(H), G, Pitch); }
SVJ(void, stopSound)(JNIEnv*, jclass, jlong P, jint H, jfloat F) { sv_stop(E(P), sv_handle(H), F); }
SVJ(jint, note)(JNIEnv*, jclass, jint I, jint R, jint S, jint O, jint D) { return sv_note(I, R, S, O, D); }
SVJ(jint, openPlayer__J)(JNIEnv*, jclass, jlong P) { return sv_open_player(E(P)); }
SVJ(void, setPlayer__JIIII)(JNIEnv*, jclass, jlong P, jint N, jint I, jint R, jint S) { sv_set_player(E(P), N, I, R, S); }
SVJ(void, placePlayer__JIFFF)(JNIEnv*, jclass, jlong P, jint N, jfloat X, jfloat Y, jfloat Z) { sv_place_player(E(P), N, X, Y, Z); }
SVJ(jboolean, press__JIIIFF)(JNIEnv*, jclass, jlong P, jint N, jint K, jint M, jfloat S, jfloat D) { return sv_press(E(P), N, K, M, S, D) != 0; }
SVJ(void, release__JIIF)(JNIEnv*, jclass, jlong P, jint N, jint K, jfloat D) { sv_release(E(P), N, K, D); }
SVJ(void, hands)(JNIEnv*, jclass, jlong P, jint N, jint W, jfloat V) { sv_engine* X = E(P); if (W == 0) sv_bend(X, N, V); else if (W == 1) sv_breath(X, N, V); else if (W == 2) sv_pedal(X, N, V > 0.5f); else sv_close_player(X, N, V); }
SVJ(jint, make__JI_3B_3BFI)(JNIEnv* J, jclass, jlong P, jint K, jbyteArray T, jbyteArray L, jfloat S, jint V) { return sv_make(E(P), K, Bytes(J, T).Str(), Bytes(J, L).Str(), S, V); }
SVJ(jint, state__JI)(JNIEnv*, jclass, jlong P, jint M) { return sv_made_state(E(P), M); }
SVJ(jbyteArray, words)(JNIEnv* J, jclass, jlong P, jint W, jint M) { sv_engine* X = E(P); return Text(J, W == 0 ? sv_made_why(X, M) : W == 1 ? sv_made_link(X, M) : W == 2 ? sv_request_method(X) : W == 3 ? sv_request_path(X) : sv_request_body(X)); }
SVJ(jint, playMade__JIFI)(JNIEnv*, jclass, jlong P, jint M, jfloat G, jint S) { sv_how H; sv_how_default(&H); H.gain = G; return jint(sv_play_made(E(P), M, &H, S)); }
SVJ(jint, nextRequest__J)(JNIEnv*, jclass, jlong P) { return jint(sv_next_request(E(P))); }
SVJ(void, answer__JII_3B)(JNIEnv* J, jclass, jlong P, jint R, jint S, jbyteArray A) { Bytes X(J, A); sv_answer(E(P), uint32_t(R), S, X.V.data(), uint32_t(X.V.size())); }
SVJ(jint, lost__J)(JNIEnv*, jclass, jlong P) { return jint(sv_lost(E(P))); }
SVJ(jfloat, peak__J)(JNIEnv*, jclass, jlong P) { return sv_peak(E(P)); }
