using UnityEngine;
namespace PineRidge.Core
{
    public class GameClock : MonoBehaviour
    {
        public static GameClock Instance { get; private set; }

        [SerializeField] private float dayLengthSeconds = 600f;
        [SerializeField] private float timeScale = 1f;

        public float CurrentTime { get; private set; }
        public int DayNumber { get; private set; } = 1;

        public float TimeScale
        {
            get => timeScale;
            set => timeScale = Mathf.Clamp(value, 0.1f, 10f);
        }

        private void Awake()
        {
            if (Instance != null) { Destroy(gameObject); return; }
            Instance = this;
            DontDestroyOnLoad(gameObject);
            CurrentTime = dayLengthSeconds * 0.1f; // 09:00 in an 08:00-18:00 day
        }

        private void Update()
        {
            if (CurrentTime >= dayLengthSeconds)
            {
                CurrentTime -= dayLengthSeconds;
                DayNumber++;
                GameEvents.PublishDayEnded();
                GameEvents.PublishNotify("Day " + DayNumber + " begins!");
            }
            CurrentTime += Time.deltaTime * timeScale;
        }

        public string GetFormattedTime()
        {
            float progress = CurrentTime / dayLengthSeconds;
            int hour = Mathf.FloorToInt(progress * 10f) + 8;
            int minute = Mathf.FloorToInt((progress * 10f - Mathf.Floor(progress * 10f)) * 60f);
            return string.Format("{0:D2}:{1:D2}", hour, minute);
        }

        public void SetDay(int day)
        {
            DayNumber = Mathf.Max(1, day);
        }
    }
}
