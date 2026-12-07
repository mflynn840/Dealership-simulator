using UnityEngine;
using UnityEngine.UI;
using PineRidge.Core;
using PineRidge.Vehicles;
using PineRidge.Inventory;

namespace PineRidge.UI
{
    /// <summary>
    /// M3 dealership computer: inventory table with pricing info and a
    /// simple vehicle-order panel (factory order with delivery delay and cost).
    /// Attach to a canvas panel; wire the serialized fields in the scene.
    /// </summary>
    public class DealershipComputerUI : MonoBehaviour
    {
        [Header("Panels")]
        [SerializeField] private GameObject inventoryPanel;
        [SerializeField] private GameObject orderPanel;
        [SerializeField] private GameObject mainPanel;

        [Header("Inventory list")]
        [SerializeField] private Transform inventoryListParent;
        [SerializeField] private GameObject inventoryRowPrefab;
        [SerializeField] private Button closeInventoryButton;
        [SerializeField] private Button openOrderButton;

        [Header("Order panel")]
        [SerializeField] private Dropdown orderVehicleDropdown;
        [SerializeField] private Text orderCostText;
        [SerializeField] private Text orderEtaText;
        [SerializeField] private Button orderPlaceButton;
        [SerializeField] private Button orderCancelButton;
        [SerializeField] private Text orderResultText;

        private static DealershipComputerUI instance;
        public static DealershipComputerUI Instance => instance;

        private readonly System.Collections.Generic.List<PendingOrder> pendingOrders = new System.Collections.Generic.List<PendingOrder>();

        [System.Serializable]
        public class PendingOrder
        {
            public string stockNumber;
            public int acquisitionCost;
            public int daysUntilDelivery;
            public string modelName;
        }

        private void Awake()
        {
            instance = this;
            if (closeInventoryButton != null) closeInventoryButton.onClick.AddListener(ShowMain);
            if (openOrderButton != null) openOrderButton.onClick.AddListener(ShowOrderPanel);
            if (orderPlaceButton != null) orderPlaceButton.onClick.AddListener(PlaceOrder);
            if (orderCancelButton != null) orderCancelButton.onClick.AddListener(ShowMain);
            GameEvents.DayEnded += OnDayEnded;
            ShowMain();
        }

        private void OnDestroy()
        {
            GameEvents.DayEnded -= OnDayEnded;
            if (instance == this) instance = null;
        }

        private void OnDayEnded()
        {
            AdvanceOrders();
        }

        public void ShowMain()
        {
            if (mainPanel != null) mainPanel.SetActive(true);
            if (inventoryPanel != null) inventoryPanel.SetActive(false);
            if (orderPanel != null) orderPanel.SetActive(false);
        }

        public void ShowInventory()
        {
            if (mainPanel != null) mainPanel.SetActive(false);
            if (inventoryPanel != null) inventoryPanel.SetActive(true);
            if (orderPanel != null) orderPanel.SetActive(false);
            RefreshInventoryList();
        }

        public void ShowOrderPanel()
        {
            if (mainPanel != null) mainPanel.SetActive(false);
            if (inventoryPanel != null) inventoryPanel.SetActive(false);
            if (orderPanel != null) orderPanel.SetActive(true);
            RefreshOrderDropdown();
            if (orderResultText != null) orderResultText.text = "";
        }

        private void RefreshInventoryList()
        {
            if (inventoryListParent == null) return;
            for (int i = inventoryListParent.childCount - 1; i >= 0; i--)
                Destroy(inventoryListParent.GetChild(i).gameObject);

            var inv = InventoryService.Instance;
            if (inv == null) return;

            foreach (var v in inv.Vehicles)
            {
                GameObject row;
                if (inventoryRowPrefab != null)
                    row = Instantiate(inventoryRowPrefab, inventoryListParent);
                else
                {
                    row = new GameObject("Row_" + v.stockNumber);
                    row.transform.SetParent(inventoryListParent, false);
                    var txt = row.AddComponent<Text>();
                    if (txt.font == null) txt.font = Resources.GetBuiltinResource<Font>("LegacyRuntime.ttf");
                    txt.fontSize = 16;
                    txt.color = Color.white;
                }

                int market = PricingEngine.MarketValue(v);
                int rec = PricingEngine.RecommendedListPrice(v);
                string status = v.status.ToString();
                var label = row.GetComponent<Text>();
                if (label != null)
                {
                    label.text = v.stockNumber + "  " + (v.definition != null ? v.definition.modelName : "?") +
                                 "  list $" + v.listPrice.ToString("N0") +
                                 "  mkt $" + market.ToString("N0") +
                                 "  rec $" + rec.ToString("N0") +
                                 "  [" + status + "]";
                }
            }
        }

        private void RefreshOrderDropdown()
        {
            if (orderVehicleDropdown == null) return;
            orderVehicleDropdown.ClearOptions();
            var options = new System.Collections.Generic.List<string>();
            foreach (var def in OrderCatalog.All)
            {
                options.Add(def.modelName + " — $" + def.baseAcquisitionCost.ToString("N0") + " (" + def.deliveryDays + "d)");
            }
            orderVehicleDropdown.AddOptions(options);
            if (options.Count > 0) orderVehicleDropdown.value = 0;
            UpdateOrderInfo();
        }

        public void UpdateOrderInfo()
        {
            if (orderVehicleDropdown == null || orderCostText == null) return;
            int idx = orderVehicleDropdown.value;
            if (idx < 0 || idx >= OrderCatalog.All.Count) { if (orderCostText != null) orderCostText.text = ""; return; }
            var def = OrderCatalog.All[idx];
            if (orderCostText != null) orderCostText.text = "Acquisition cost: $" + def.baseAcquisitionCost.ToString("N0") +
                "  |  Expected market value: $" + def.baseMarketValue.ToString("N0");
            if (orderEtaText != null) orderEtaText.text = "Delivery in " + def.deliveryDays + " day(s)";
        }

        public void PlaceOrder()
        {
            if (orderVehicleDropdown == null) return;
            int idx = orderVehicleDropdown.value;
            if (idx < 0 || idx >= OrderCatalog.All.Count) return;
            var def = OrderCatalog.All[idx];

            if (GameManager.Instance != null && GameManager.Instance.CurrentCash < def.baseAcquisitionCost)
            {
                if (orderResultText != null) orderResultText.text = "Not enough cash! Need $" + def.baseAcquisitionCost.ToString("N0");
                return;
            }

            if (GameManager.Instance != null)
                GameManager.Instance.AddCash(-def.baseAcquisitionCost);

            var order = new PendingOrder
            {
                stockNumber = "ORD-" + (pendingOrders.Count + 1).ToString("D3"),
                acquisitionCost = def.baseAcquisitionCost,
                daysUntilDelivery = def.deliveryDays,
                modelName = def.modelName
            };
            pendingOrders.Add(order);
            if (orderResultText != null) orderResultText.text = "Ordered " + def.modelName + " (" + order.stockNumber + ") — arrives in " + def.deliveryDays + " day(s).";
            GameEvents.PublishNotify("Ordered " + def.modelName + " for $" + def.baseAcquisitionCost.ToString("N0"));
        }

        /// <summary>Call from GameClock on day end to advance delivery timers.</summary>
        public void AdvanceOrders()
        {
            for (int i = pendingOrders.Count - 1; i >= 0; i--)
            {
                var o = pendingOrders[i];
                o.daysUntilDelivery--;
                if (o.daysUntilDelivery <= 0)
                {
                    var def = FindDefByName(o.modelName);
                    if (def != null && InventoryService.Instance != null)
                    {
                        InventoryService.Instance.AddVehicle(def, o.acquisitionCost, o.stockNumber);
                        GameEvents.PublishNotify("Delivery arrived: " + o.modelName + " (" + o.stockNumber + ")");
                    }
                    pendingOrders.RemoveAt(i);
                }
            }
        }

        private VehicleDefinition FindDefByName(string modelName)
        {
            foreach (var def in OrderCatalog.All)
                if (def.modelName == modelName) return def;
            // Fallback: search loaded vehicle definition assets at runtime
            var inv = InventoryService.Instance;
            if (inv != null)
            {
                foreach (var v in inv.Vehicles)
                    if (v.definition != null && v.definition.modelName == modelName) return v.definition;
            }
            return null;
        }

        public int PendingOrderCount => pendingOrders.Count;
    }

    /// <summary>
    /// Static catalog of factory-orderable vehicles for the order screen (M3).
    /// Populated from VehicleDefinition assets under Resources/, or set via SetCatalog.
    /// </summary>
    public static class OrderCatalog
    {
        private static System.Collections.Generic.List<VehicleDefinition> all;

        public static System.Collections.Generic.List<VehicleDefinition> All
        {
            get
            {
                if (all == null)
                {
                    all = new System.Collections.Generic.List<VehicleDefinition>();
                    var defs = Resources.LoadAll<VehicleDefinition>("");
                    foreach (var d in defs) all.Add(d);
                }
                return all;
            }
        }

        public static void SetCatalog(System.Collections.Generic.List<VehicleDefinition> defs)
        {
            all = defs ?? new System.Collections.Generic.List<VehicleDefinition>();
        }
    }
}