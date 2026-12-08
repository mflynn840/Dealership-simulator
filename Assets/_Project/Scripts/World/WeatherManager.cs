using UnityEngine;
using PineRidge.Core;

namespace PineRidge.World
{
    /// <summary>
    /// M5 weather system: cycles WeatherState (Clear/Overcast/Rain/Fog),
    /// tweaks ambient light/fog and exposes a modifier that CustomerSpawner
    /// and marketing can use (rain slows foot traffic, fog dims visibility).
    /// </summary>
    public class WeatherManager : MonoBehaviour
    {
        public static WeatherManager Instance { get; private set; }

        [Range(0f, 1f)] public float FootTrafficModifier = 1f;

        [SerializeField] private Light sun;
        [SerializeField] private float secondsPerWeatherChange = 180f;

        private float _timer;
        private WeatherState _current = WeatherState.Clear;

        public WeatherState Current
        {
            get => _current;
            private set
            {
                if (_current == value) return;
                _current = value;
                ApplyWeather();
                GameEvents.PublishNotify("Weather: " + value);
            }
        }

        private void Awake()
        {
            if (Instance != null) { Destroy(gameObject); return; }
            Instance = this;
        }

        private void OnDestroy()
        {
            if (Instance == this) Instance = null;
        }

        private void Update()
        {
            _timer += Time.deltaTime;
            if (_timer >= secondsPerWeatherChange)
            {
                _timer = 0f;
                RollNewWeather();
            }
        }

        private void RollNewWeather()
        {
            int roll = Random.Range(0, 100);
            if (roll < 40) Current = WeatherState.Clear;
            else if (roll < 65) Current = WeatherState.Overcast;
            else if (roll < 85) Current = WeatherState.Rain;
            else Current = WeatherState.Fog;
        }

        private void ApplyWeather()
        {
            switch (_current)
            {
                case WeatherState.Clear:
                    FootTrafficModifier = 1f;
                    if (sun != null) sun.intensity = 1.0f;
                    break;
                case WeatherState.Overcast:
                    FootTrafficModifier = 0.9f;
                    if (sun != null) sun.intensity = 0.75f;
                    break;
                case WeatherState.Rain:
                    FootTrafficModifier = 0.7f;
                    if (sun != null) sun.intensity = 0.55f;
                    break;
                case WeatherState.Fog:
                    FootTrafficModifier = 0.8f;
                    if (sun != null) sun.intensity = 0.65f;
                    break;
            }
        }
    }
}
