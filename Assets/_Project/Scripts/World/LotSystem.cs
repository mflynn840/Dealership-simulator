using UnityEngine;
using PineRidge.Core;
using PineRidge.Vehicles;

namespace PineRidge.World
{
    public class LotSystem : MonoBehaviour
    {
        public static LotSystem Instance { get; private set; }

        [System.Serializable]
        public class LotSlot
        {
            public string slotId;
            public Vector3 position;
            public LotSlotState state = LotSlotState.Available;
            public string vehicleStockNumber = "";
        }

        [SerializeField] private LotSlot[] slots;
        private System.Collections.Generic.List<LotSlot> _slots = new System.Collections.Generic.List<LotSlot>();

        private void Awake()
        {
            if (Instance != null) { Destroy(gameObject); return; }
            Instance = this;
            _slots.AddRange(slots);
        }

        public bool AssignVehicleToSlot(string stockNumber, string slotId)
        {
            var slot = _slots.Find(s => s.slotId == slotId);
            if (slot == null || slot.state != LotSlotState.Available) return false;
            slot.state = LotSlotState.Occupied;
            slot.vehicleStockNumber = stockNumber;
            GameEvents.PublishNotify("Vehicle " + stockNumber + " assigned to slot " + slotId);
            return true;
        }

        public void ReleaseSlot(string slotId)
        {
            var slot = _slots.Find(s => s.slotId == slotId);
            if (slot != null)
            {
                slot.state = LotSlotState.Available;
                slot.vehicleStockNumber = "";
            }
        }

        public LotSlot GetSlot(string slotId) => _slots.Find(s => s.slotId == slotId);
    }
}