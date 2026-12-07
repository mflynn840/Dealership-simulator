using UnityEngine;
using System;
using PineRidge.Core;

namespace PineRidge.Vehicles
{
    [Serializable]
    public class VehicleInstance
    {
        public string stockNumber;
        public VehicleDefinition definition;
        public VehicleSaleStatus status = VehicleSaleStatus.ReadyForSale;
        public int acquisitionCost;
        public int listPrice;
        public float odometer;
        public float condition = 0.8f; // 0-1
        public float fuel = 1f; // 0-1
        public int priorOwners;
        public int daysInStock;
        public string lotSlotId = "";
        public Color paintColor;
        public string trim = "Base";

        public int GrossMargin(int salePrice) => salePrice - acquisitionCost;

        public float PresentationScore()
        {
            float score = condition * 70f;
            score += Mathf.Min(daysInStock < 10 ? 15f : 5f, 15f);
            if (!string.IsNullOrEmpty(lotSlotId)) score += 10f;
            return Mathf.Clamp(score, 0f, 100f);
        }
    }
}
