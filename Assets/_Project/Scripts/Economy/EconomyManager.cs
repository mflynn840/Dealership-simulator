using UnityEngine;
using PineRidge.Core;

namespace PineRidge.Economy
{
    public class EconomyManager : MonoBehaviour
    {
        public static EconomyManager Instance { get; private set; }

        [SerializeField] private int startingCash = 50000;
        [SerializeField] private int dailyOperatingCost = 500;
        [SerializeField] private float marketMultiplier = 1f;

        private void Awake()
        {
            if (Instance != null) { Destroy(gameObject); return; }
            Instance = this;
        }

        public void ProcessDailyExpenses()
        {
            if (GameManager.Instance != null)
            {
                GameManager.Instance.AddCash(-dailyOperatingCost);
                GameEvents.PublishNotify("Daily expenses: -$" + dailyOperatingCost);
            }
        }

        public int GetMarketValue(Vehicles.VehicleInstance vehicle)
        {
            if (vehicle == null || vehicle.definition == null) return 0;
            int baseValue = vehicle.definition.baseMarketValue;
            float conditionFactor = 0.5f + (vehicle.condition * 0.5f);
            int mileageFactor = Mathf.Max(0, 100 - Mathf.RoundToInt(vehicle.odometer / 1000f));
            return Mathf.RoundToInt(baseValue * conditionFactor * (mileageFactor / 100f) * marketMultiplier);
        }

        public void SetMarketMultiplier(float mult)
        {
            marketMultiplier = mult;
            GameEvents.PublishNotify("Market adjusted: " + mult.ToString("F2"));
        }
    }
}
