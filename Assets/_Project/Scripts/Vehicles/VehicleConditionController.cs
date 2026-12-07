using UnityEngine;
using PineRidge.Core;

namespace PineRidge.Vehicles
{
    /// <summary>
    /// Vehicle condition model (M3): cosmetic + mechanical condition 0..1,
    /// odometer, and reconditioning actions that cost cash and restore condition.
    /// Condition feeds PricingEngine (market value scales with condition) and
    /// customer satisfaction.
    /// </summary>
    public class VehicleConditionController : MonoBehaviour
    {
        [SerializeField] private float conditionDecayPerDay = 0.01f;

        private void Start()
        {
            GameEvents.DayEnded += OnDayEnded;
        }

        private void OnDestroy()
        {
            GameEvents.DayEnded -= OnDayEnded;
        }

        private void OnDayEnded()
        {
            var inv = Inventory.InventoryService.Instance;
            if (inv == null) return;
            foreach (var v in inv.Vehicles)
            {
                if (v == null) continue;
                // Only cars on the lot degrade; delivered cars are the buyer's problem.
                if (v.status == VehicleSaleStatus.ReadyForSale || v.status == VehicleSaleStatus.Reserved || v.status == VehicleSaleStatus.InTestDrive)
                {
                    v.condition = Mathf.Clamp01(v.condition - conditionDecayPerDay);
                }
            }
        }
    }
}