// The engine as a Unity component. Put it on any object; it hears from where the AudioListener is.
//     SoundverseAudio.Instance.Play("Crash", transform.position);
#if UNITY_5_3_OR_NEWER
using System.Collections;
using UnityEngine;
using UnityEngine.Networking;

namespace Soundverse
{
	[AddComponentMenu("Audio/Soundverse"), RequireComponent(typeof(AudioSource)), DefaultExecutionOrder(1000)]
	public sealed class SoundverseAudio : MonoBehaviour
	{
		public static SoundverseAudio Instance { get; private set; }
		[Tooltip("The address of your own relay (tools/relay.py), for sounds made by Soundverse. Never put an API key into a game.")]
		public string relay = "";
		public SoundverseEngine Engine { get; private set; }

		AudioListener ears; Vector3 was; bool heard; float[] two = new float[0];

		void Awake()
		{
			if (Instance != null && Instance != this) { Destroy(this); return; }
			Instance = this; Engine = new SoundverseEngine(AudioSettings.outputSampleRate);
			// Unity only calls OnAudioFilterRead while a source plays; this one plays nothing and is not placed.
			AudioSource s = GetComponent<AudioSource>(); s.clip = null; s.spatialBlend = 0f; s.loop = true; s.bypassEffects = true; s.Play();
		}
		void OnDestroy() { if (Instance == this) { Instance = null; } Engine?.Dispose(); }

		void LateUpdate()
		{
			if (Engine == null) return;
			if (ears == null || !ears.isActiveAndEnabled) { ears = FindAnyObjectByType<AudioListener>(); heard = false; }
			if (ears != null)
			{
				Transform t = ears.transform; Vector3 p = t.position, r = t.right, v = heard && Time.deltaTime > 0f ? (p - was) / Time.deltaTime : Vector3.zero;
				if (v.sqrMagnitude > 10000f) v = Vector3.zero;      // moved elsewhere, not flown there
				was = p; heard = true; Engine.Ears(p.x, p.y, p.z, r.x, r.y, r.z, v.x, v.y, v.z);
			}
			Engine.Tick(Time.unscaledDeltaTime);
			foreach (Request q in Engine.Requests()) StartCoroutine(Ask(q));
		}

		void OnAudioFilterRead(float[] data, int channels)
		{
			SoundverseEngine e = Engine; if (e == null) return;
			int frames = data.Length / channels;
			if (channels == 2) { e.Render(data, frames); return; }
			if (two.Length < 2 * frames) two = new float[2 * frames];
			if (!e.Render(two, frames)) return;
			for (int i = 0; i < frames; ++i) for (int c = 0; c < channels; ++c) data[i * channels + c] = channels == 1 ? 0.5f * (two[2 * i] + two[2 * i + 1]) : c < 2 ? two[2 * i + c] : 0f;
		}

		/// <summary>A free sound, simply there.</summary>
		public uint Play(string sound, float gain = 1f) { How h = How.Default; h.Gain = gain; return Engine.Play(sound, h); }
		/// <summary>A free sound from a place in the world.</summary>
		public uint Play(string sound, Vector3 at, float gain = 1f) => Engine.Play(sound, How.At(at.x, at.y, at.z, gain));
		/// <summary>A recording of your own. The number is for Engine.Play.</summary>
		public int Add(AudioClip clip)
		{
			var f = new float[clip.samples * clip.channels]; if (!clip.GetData(f, 0)) return -1;
			var s = new short[f.Length]; for (int i = 0; i < f.Length; ++i) s[i] = (short)Mathf.RoundToInt(Mathf.Clamp(f[i], -1f, 1f) * 32767f);
			return Engine.AddPcm(s, clip.channels, clip.frequency);
		}

		IEnumerator Ask(Request q)
		{
			if (string.IsNullOrEmpty(relay)) { Engine.Answer(q.Id, 400, System.Text.Encoding.UTF8.GetBytes("{\"message\":\"no relay: give the Soundverse component the address of your relay\"}")); yield break; }
			using (var r = new UnityWebRequest(relay.TrimEnd('/') + q.Path, q.Method))
			{
				r.downloadHandler = new DownloadHandlerBuffer();
				if (q.Body.Length > 0) { r.uploadHandler = new UploadHandlerRaw(System.Text.Encoding.UTF8.GetBytes(q.Body)); r.SetRequestHeader("Content-Type", "application/json"); }
				yield return r.SendWebRequest();
				if (Engine != null && this != null) Engine.Answer(q.Id, (int)r.responseCode, r.downloadHandler.data);
			}
		}
	}
}
#endif
