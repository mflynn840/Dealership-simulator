using UnityEngine;
using PineRidge.Core;
using PineRidge.Vehicles;
using PineRidge.Inventory;

namespace PineRidge.Inventory
{
    /// <summary>
    /// Reconditioning actions (M3): spend cash to restore a vehicle's condition.
    /// Simple hands-on interactions, no minigame gating (per plan section 5).
    /// Costs scale with the amount of condition restored.
    /// </summary>
    public static class ReconditioningService
    {
        // Cost per 0.1 condition restored; details/cosmetic work is cheaper than mechanical.
        public const float DetailCostPerTenth = 120f;
        public const float MechanicalCostPerTenth = 260f;

        public static Result<float> Recondition(VehicleInstance vehicle, float targetCondition, bool mechanical)
        {
            if (vehicle == null) return Result<float>.Fail("No vehicle");
            if (targetCondition <= vehicle.condition)
                return Result<float>.Fail("Target condition must be higher than current (" + (vehicle.condition * 100f).ToString("F0") + "%)");
            targetCondition = Mathf.Clamp01(targetCondition);

            float gain = targetCondition - vehicle.condition;
            float perTenth = mechanical ? MechanicalCostPerTenth : DetailCostPerTenth;
            int cost = Mathf.RoundToInt(gain * 10f * perTenth);

            if (GameManager.Instance != null && GameManager.Instance.CurrentCash < cost)
                return Result<float>.Fail("Not enough cash: need $" + cost.ToString("N0"));

            if (GameManager.Instance != null)
                GameManager.Instance.AddCash(-cost);

            vehicle.condition = targetCondition;
            string label = mechanical ? "mechanical service" : "detail";
            GameEvents.PublishNotify("Reconditioned " + vehicle.stockNumber + " (" + label + ", -$" + cost.ToString("N0") + ")");
            return Result<float>.Ok(targetCondition, "Reconditioned for $" + cost.ToString("N0"));
        }

        /// <summary>Quick one-click full detail: restore to at least 0.9 condition.</summary>
        public static Result<float> QuickDetail(VehicleInstance vehicle)
        {
            return Recondition(vehicle, Mathf.Max(0.9f, vehicle.condition + 0.2f), false);
        }

        /// <summary>Full mechanical service: restore to at least 0.95 condition.</summary>
        public static Result<float> FullService(VehicleInstance vehicle)
        {
            return Recondition(vehicle, Mathf.Max(0.95f, vehicle.condition + 0.25f), true);
        }
    }
}