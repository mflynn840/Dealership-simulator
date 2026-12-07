using UnityEngine;
using PineRidge.Core;
using PineRidge.Vehicles;

namespace PineRidge.Inventory
{
    /// <summary>
    /// M3: pricing engine. Computes recommended list price, market value,
    /// profit guidance and per-customer willingness-to-pay from a vehicle
    /// instance, its condition, days in stock and the market multiplier.
    /// </summary>
    public static class PricingEngine
    {
        public static int MarketValue(VehicleInstance v, float marketMultiplier = 1f)
        {
            if (v == null || v.definition == null) return 0;
            float conditionFactor = 0.5f + v.condition * 0.5f;
            int mileageFactor = Mathf.Max(20, 100 - Mathf.RoundToInt(v.odometer / 1000f));
            int agePenalty = Mathf.Clamp(v.daysInStock * 2, 0, 20);
            return Mathf.RoundToInt(v.definition.baseMarketValue * conditionFactor * (mileageFactor / 100f) * marketMultiplier * (1f - agePenalty / 100f));
        }

        public static int RecommendedListPrice(VehicleInstance v, float marketMultiplier = 1f)
        {
            int market = MarketValue(v, marketMultiplier);
            // Small premium for presentation, discounted slightly when stock ages
            float ageDiscount = Mathf.Clamp01(v.daysInStock / 30f) * 0.08f;
            return Mathf.RoundToInt(market * 1.05f * (1f - ageDiscount));
        }

        public static int MinAcceptablePrice(VehicleInstance v)
        {
            return Mathf.RoundToInt(v.acquisitionCost * 0.9f);
        }

        public static int SuggestedProfitMargin(VehicleInstance v)
        {
            // Older stock needs a fatter nominal margin to move
            return v.daysInStock > 21 ? 8 : 5;
        }

        /// <summary>
        /// Willingness to pay for a specific customer: budget fit plus
        /// class preference bonus, minus trust-based haggling room.
        /// </summary>
        public static int WillingnessToPay(VehicleInstance v, Customers.CustomerInstance c, float marketMultiplier = 1f)
        {
            if (v == null || c == null) return 0;
            int market = MarketValue(v, marketMultiplier);
            float budgetFit = 1f;
            if (c.budgetMax >= market) budgetFit = 1f;
            else if (c.budgetMax >= market * 0.85f) budgetFit = 0.95f;
            else budgetFit = 0.8f;

            float classBonus = 1f;
            if (!string.IsNullOrEmpty(c.preferredClass) && c.preferredClass != "any" &&
                v.definition != null && v.definition.vehicleClass == c.preferredClass)
                classBonus = 1.08f;

            float trustFactor = 0.9f + c.trust * 0.2f; // higher trust accepts slightly higher prices

            return Mathf.RoundToInt(market * budgetFit * classBonus * trustFactor);
        }

        /// <summary>
        /// Probability (0-1) the customer accepts an offered price vs their willingness.
        /// </summary>
        public static float AcceptanceChance(VehicleInstance v, Customers.CustomerInstance c, int offerPrice, float marketMultiplier = 1f)
        {
            int wtp = WillingnessToPay(v, c, marketMultiplier);
            if (wtp <= 0) return 0f;
            float ratio = (float)offerPrice / wtp;
            // 1.0 acceptance at/below WTP, decays after; patience buys tolerance
            if (ratio <= 1f) return Mathf.Lerp(0.9f, 1f, c.patience * 0.5f);
            float overage = ratio - 1f;
            float decay = 0.8f - c.patience * 0.3f; // patient customers tolerate more
            return Mathf.Clamp01(1f - overage / decay);
        }
    }
}