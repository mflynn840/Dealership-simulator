using UnityEngine;
namespace PineRidge.Inventory
{
    public class InventoryService : MonoBehaviour
    {
        public static InventoryService Instance { get; private set; }
        private readonly System.Collections.Generic.List<PineRidge.Vehicles.VehicleInstance> vehicles = new System.Collections.Generic.List<PineRidge.Vehicles.VehicleInstance>();
        public System.Collections.Generic.IReadOnlyList<PineRidge.Vehicles.VehicleInstance> Vehicles => vehicles;

        private void Awake()
        {
            if (Instance != null) { Destroy(gameObject); return; }
            Instance = this;
            DontDestroyOnLoad(gameObject);
        }

        public PineRidge.Vehicles.VehicleInstance AddVehicle(PineRidge.Vehicles.VehicleDefinition def, int acquisitionCost, string stockNumber = null)
        {
            var v = new PineRidge.Vehicles.VehicleInstance
            {
                stockNumber = stockNumber ?? "STK-" + (vehicles.Count + 1).ToString("D3"),
                definition = def,
                acquisitionCost = acquisitionCost,
                listPrice = def != null ? def.baseMarketValue : 0,
                status = PineRidge.Core.VehicleSaleStatus.ReadyForSale,
                paintColor = def != null ? def.defaultPaint : Color.white,
                odometer = Random.Range(0, 30000),
                condition = Random.Range(0.6f, 0.95f),
                fuel = 0.5f,
                priorOwners = Random.Range(0, 3),
                daysInStock = 0
            };
            vehicles.Add(v);
            PineRidge.Core.GameEvents.PublishNotify("Added vehicle " + v.stockNumber + " to inventory");
            return v;
        }

        public bool SellVehicle(string stockNumber, int salePrice)
        {
            var v = vehicles.Find(x => x.stockNumber == stockNumber);
            if (v == null) return false;
            v.status = PineRidge.Core.VehicleSaleStatus.DeliveredToBuyer;
            PineRidge.Core.GameEvents.PublishVehicleSold(v);
            return true;
        }

        public void EndOfDay()
        {
            foreach (var v in vehicles)
            {
                if (v.status == PineRidge.Core.VehicleSaleStatus.ReadyForSale || v.status == PineRidge.Core.VehicleSaleStatus.Reserved)
                {
                    v.daysInStock++;
                    int cost = v.definition != null ? v.definition.carryingCostPerDay : 15;
                    if (PineRidge.Core.GameManager.Instance != null) PineRidge.Core.GameManager.Instance.AddCash(-cost);
                }
            }
        }
    }
}