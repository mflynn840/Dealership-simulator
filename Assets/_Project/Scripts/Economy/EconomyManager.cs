using UnityEngine;
using PineRidge.Core;

namespace PineRidge.Economy
{
    public class EconomyManager : MonoBehaviour
    {
        public static EconomyManager Instance { get; private set; }

        public int StartingCash = 50000;
        [SerializeField] private int dailyOperatingCost = 500;
        [SerializeField] private float marketMultiplier = 1f;

        public int LastDayProfit { get; private set; }
        public float MarketMultiplier => marketMultiplier;

        private void Awake()
        {
            if (Instance != null) { Destroy(gameObject); return; }
            Instance = this;
        }

        public void ProcessDailyExpenses()
        {
            int before = GameManager.Instance != null ? GameManager.Instance.CurrentCash : 0;
            if (GameManager.Instance != null)
            {
                GameManager.Instance.AddCash(-dailyOperatingCost);
                GameEvents.PublishNotify("Daily expenses: -$" + dailyOperatingCost);
            }
            LastDayProfit = (GameManager.Instance != null ? GameManager.Instance.CurrentCash : before) - before;
        }

        public int GetMarketValue(Vehicles.VehicleInstance vehicle)
        {
            if (vehicle == null || vehicle.definition == null) return 0;
            int baseValue = vehicle.definition.baseMarketValue;
            float conditionFactor = 0.5f + (vehicle.condition * 0.5f);
            int mileageFactor = Mathf.Max(0, 100 - Mathf.RoundToInt(vehicle.odometer / 1000f));
            return Mathf.RoundToInt(baseValue * conditionFactor * (mileageFactor / 100f) * marketMultiplier);
        }

        public void ResetCash()
        {
            if (GameManager.Instance != null)
            {
                GameManager.Instance.SetCash(StartingCash);
                GameEvents.PublishNotify("Cash reset to $" + StartingCash.ToString("N0"));
            }
        }

        public void SetMarketMultiplier(float mult)
        {
            marketMultiplier = mult;
            GameEvents.PublishNotify("Market adjusted: " + mult.ToString("F2"));
        }
    }
}
