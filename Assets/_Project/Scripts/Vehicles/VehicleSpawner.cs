using UnityEngine;
using PineRidge.Core;

namespace PineRidge.Vehicles
{
    public class VehicleSpawner : MonoBehaviour
    {
        [SerializeField] private VehicleDefinition[] availableVehicles;
        [SerializeField] private int startingInventoryCount = 3;

        private void Start()
        {
            if (Inventory.InventoryService.Instance != null && availableVehicles.Length > 0)
            {
                for (int i = 0; i < startingInventoryCount; i++)
                {
                    var def = availableVehicles[Random.Range(0, availableVehicles.Length)];
                    Inventory.InventoryService.Instance.AddVehicle(def, def.baseAcquisitionCost);
                }
            }
        }
    }
}