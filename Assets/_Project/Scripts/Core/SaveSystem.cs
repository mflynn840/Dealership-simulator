using UnityEngine;
using PineRidge.Core;

namespace PineRidge.Core
{
    public class SaveSystem : MonoBehaviour
    {
        private const string SAVE_FILE = "savegame.json";

        [System.Serializable]
        public class SaveData
        {
            public int cash;
            public int reputation;
            public int day;
            public System.Collections.Generic.List<Vehicles.VehicleInstance> vehicles;
            public string saveTimestamp;
        }

        public void SaveGame()
        {
            var data = new SaveData
            {
                cash = GameManager.Instance != null ? GameManager.Instance.CurrentCash : 0,
                reputation = GameManager.Instance != null ? GameManager.Instance.Reputation : 50,
                day = GameClock.Instance != null ? GameClock.Instance.DayNumber : 1,
                vehicles = new System.Collections.Generic.List<Vehicles.VehicleInstance>(),
                saveTimestamp = System.DateTime.Now.ToString("yyyy-MM-dd HH:mm:ss")
            };

            string json = JsonUtility.ToJson(data, true);
            string path = System.IO.Path.Combine(Application.persistentDataPath, SAVE_FILE);
            System.IO.File.WriteAllText(path, json);
            GameEvents.PublishNotify("Game saved to " + path);
        }

        public void LoadGame()
        {
            string path = System.IO.Path.Combine(Application.persistentDataPath, SAVE_FILE);
            if (!System.IO.File.Exists(path))
            {
                GameEvents.PublishNotify("No save file found, starting new game");
                return;
            }

            string json = System.IO.File.ReadAllText(path);
            var data = JsonUtility.FromJson<SaveData>(json);
            if (GameManager.Instance != null)
            {
                GameManager.Instance.SetCash(data.cash);
                GameManager.Instance.SetReputation(data.reputation);
            }
            if (GameClock.Instance != null)
            {
                GameClock.Instance.SetDay(data.day);
            }
            GameEvents.PublishNotify("Game loaded from save");
        }
    }
}