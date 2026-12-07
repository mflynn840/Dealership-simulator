using UnityEngine;
using PineRidge.Core;

namespace PineRidge.Vehicles
{
    /// <summary>
    /// Binds physical scene cars (lot/showroom) to inventory VehicleInstances after
    /// VehicleSpawner has populated the inventory. Matches lot cars to inventory
    /// entries in order and applies the vehicle's paint colour to the renderer.
    /// </summary>
    public class LotCarBinder : MonoBehaviour
    {
        [SerializeField] private GameObject[] lotCars;
        [SerializeField] private float bindDelaySeconds = 1f;

        private void Start()
        {
            Invoke(nameof(BindCars), bindDelaySeconds);
        }

        private void BindCars()
        {
            var inventory = Inventory.InventoryService.Instance;
            if (inventory == null || lotCars == null) return;

            int bound = 0;
            foreach (var go in lotCars)
            {
                if (go == null) continue;
                if (bound >= inventory.Vehicles.Count) break;

                var instance = inventory.Vehicles[bound];
                var controller = go.GetComponent<VehicleController>();
                if (controller != null && (controller.instance == null || string.IsNullOrEmpty(controller.instance.stockNumber)))
                {
                    controller.instance = instance;
                    instance.lotSlotId = go.name;

                    var renderer = go.GetComponentInChildren<MeshRenderer>();
                    if (renderer != null && instance.definition != null)
                    {
                        var mat = renderer.material;
                        mat.color = instance.paintColor;
                    }
                    bound++;
                }
            }
            if (bound > 0)
                GameEvents.PublishNotify(bound + " cars placed on the lot");
        }
    }
}
