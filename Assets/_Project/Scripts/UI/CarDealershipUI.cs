using UnityEngine;
using PineRidge.Core;
using PineRidge.Vehicles;

namespace PineRidge.UI
{
    public class CarDealershipUI : MonoBehaviour
    {
        [SerializeField] private GameObject mainPanel;
        [SerializeField] private GameObject vehicleListPanel;
        [SerializeField] private UnityEngine.UI.Text vehicleCountText;
        [SerializeField] private UnityEngine.UI.Text cashText;

        private void Start()
        {
            GameEvents.CashChanged += OnCashChanged;
            UpdateUI();
        }

        private void OnDestroy()
        {
            GameEvents.CashChanged -= OnCashChanged;
        }

        private void OnCashChanged(int cash)
        {
            if (cashText != null) cashText.text = "Cash: $" + cash.ToString("N0");
        }

        public void ShowMainPanel()
        {
            if (mainPanel != null) mainPanel.SetActive(true);
            if (vehicleListPanel != null) vehicleListPanel.SetActive(false);
        }

        public void ShowVehicleList()
        {
            if (mainPanel != null) mainPanel.SetActive(false);
            if (vehicleListPanel != null) vehicleListPanel.SetActive(true);
            UpdateVehicleCount();
        }

        private void UpdateUI()
        {
            ShowMainPanel();
        }

        private void UpdateVehicleCount()
        {
            if (vehicleCountText != null && Inventory.InventoryService.Instance != null)
            {
                vehicleCountText.text = "Vehicles in stock: " + Inventory.InventoryService.Instance.Vehicles.Count;
            }
        }
    }
}