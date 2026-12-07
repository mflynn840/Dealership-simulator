using UnityEngine;

namespace PineRidge.Vehicles
{
    [CreateAssetMenu(fileName = "VehicleDef_", menuName = "PineRidge/Vehicle Definition")]
    public class VehicleDefinition : ScriptableObject
    {
        [Header("Identity")]
        public string modelId;
        public string manufacturer;
        public string modelName;
        public string vehicleClass = "Sedan";
        public int tier = 1; // 1=entry 2=mid 3=premium

        [Header("Economy")]
        public int baseAcquisitionCost = 15000;
        public int baseMarketValue = 18000;
        public int carryingCostPerDay = 20;
        [Tooltip("Factory-order delivery time in days (M3 orders).")]
        public int deliveryDays = 2;

        [Header("Performance")]
        public float mass = 1400f;
        public float topSpeedKmh = 180f;
        public float acceleration = 8f;
        public float brakingForce = 4000f;
        public float steeringResponse = 120f;
        public bool isElectric;
        public bool isAWD;

        [Header("Appearance")]
        public Color defaultPaint = Color.white;
        public Vector3 size = new Vector3(1.8f, 1.4f, 4.2f);
    }
}
