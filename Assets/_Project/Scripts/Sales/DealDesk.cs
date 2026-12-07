using UnityEngine;
using PineRidge.Core;
using PineRidge.Vehicles;
using PineRidge.Customers;

namespace PineRidge.Sales
{
    public class DealDesk : MonoBehaviour
    {
        public Result<bool> AttemptSale(VehicleInstance vehicle, CustomerInstance customer, int agreedPrice)
        {
            if (vehicle == null) return Result<bool>.Fail("No vehicle selected");
            if (customer == null) return Result<bool>.Fail("No customer selected");
            if (vehicle.status != VehicleSaleStatus.ReadyForSale && vehicle.status != VehicleSaleStatus.Reserved)
                return Result<bool>.Fail("Vehicle is not ready for sale");

            // M3: use PricingEngine acceptance model instead of flat budget check
            float market = 1f;
            if (Economy.EconomyManager.Instance != null)
                market = Economy.EconomyManager.Instance.MarketMultiplier;
            float chance = Inventory.PricingEngine.AcceptanceChance(vehicle, customer, agreedPrice, market);
            float threshold = 0.5f - customer.patience * 0.15f;
            if (chance < threshold)
                return Result<bool>.Fail("Customer balks at $" + agreedPrice + " (acceptance " + Mathf.RoundToInt(chance * 100f) + "%)");

            vehicle.status = VehicleSaleStatus.SoldAwaitingPickup;
            if (Inventory.InventoryService.Instance != null)
                Inventory.InventoryService.Instance.SellVehicle(vehicle.stockNumber, agreedPrice);

            if (GameManager.Instance != null)
            {
                int margin = agreedPrice - vehicle.acquisitionCost;
                GameManager.Instance.AddCash(margin);
                if (margin > 0) GameManager.Instance.ChangeReputation(2);
            }

            customer.state = CustomerJourneyState.Completed;
            customer.mood = CustomerMood.Excited;
            GameEvents.PublishNotify("SOLD! " + vehicle.definition.modelName + " for $" + agreedPrice);
            return Result<bool>.Ok(true, "Sale complete");
        }

        public int CalculateFitScore(VehicleInstance vehicle, CustomerInstance customer)
        {
            if (vehicle == null || customer == null) return 0;
            int score = 50;
            if (vehicle.definition != null && customer.preferredClass != null && vehicle.definition.vehicleClass == customer.preferredClass) score += 20;
            if (vehicle.listPrice >= customer.budgetMin && vehicle.listPrice <= customer.budgetMax) score += 20;
            if (vehicle.condition > 0.75f) score += 5;
            if (vehicle.daysInStock > 30) score += 5;
            return Mathf.Clamp(score, 0, 100);
        }
    }
}