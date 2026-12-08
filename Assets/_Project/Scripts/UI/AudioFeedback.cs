using UnityEngine;
using PineRidge.Core;

namespace PineRidge.UI
{
    /// <summary>
    /// M6 audio polish: procedurally generated UI feedback sounds (no asset
    /// dependency) triggered by game events. Generates short sine-based
    /// clips at runtime so the demo has audio without imported files.
    /// </summary>
    public class AudioFeedback : MonoBehaviour
    {
        public static AudioFeedback Instance { get; private set; }

        [Range(0f, 1f)] public float Volume = 0.5f;

        private AudioSource _source;
        private AudioClip _saleClip;
        private AudioClip _notifyClip;

        private void Awake()
        {
            if (Instance != null) { Destroy(gameObject); return; }
            Instance = this;

            _source = gameObject.AddComponent<AudioSource>();
            _saleClip = MakeTone(880f, 0.25f);
            _notifyClip = MakeTone(440f, 0.12f);
        }

        private void OnDestroy()
        {
            if (Instance == this) Instance = null;
        }

        private void OnEnable()
        {
            GameEvents.VehicleSold += _ => Play(_saleClip);
            GameEvents.Notify += m => Play(_notifyClip);
        }

        private void OnDisable()
        {
            GameEvents.VehicleSold -= _ => Play(_saleClip);
            GameEvents.Notify -= m => Play(_notifyClip);
        }

        public void Play(AudioClip clip)
        {
            if (clip != null && _source != null) _source.PlayOneShot(clip, Volume);
        }

        private static AudioClip MakeTone(float frequency, float duration)
        {
            const int sampleRate = 44100;
            int samples = Mathf.RoundToInt(sampleRate * duration);
            var data = new float[samples];
            for (int i = 0; i < samples; i++)
            {
                float t = (float)i / sampleRate;
                float envelope = Mathf.Sin(Mathf.PI * i / samples); // fade in/out
                data[i] = Mathf.Sin(2f * Mathf.PI * frequency * t) * envelope * 0.5f;
            }
            var clip = AudioClip.Create("tone_" + frequency, samples, 1, sampleRate, false);
            clip.SetData(data, 0);
            return clip;
        }
    }
}
