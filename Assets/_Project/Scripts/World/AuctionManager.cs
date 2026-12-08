using System.Collections.Generic;
using UnityEngine;
using PineRidge.Core;

namespace PineRidge.World
{
    /// <summary>
    /// M5 auction system: bid on auction lots (vehicles) that arrive daily.
    /// Pure bid logic lives in AuctionLot so it is EditMode-testable.
    /// </summary>
    public class AuctionManager : MonoBehaviour
    {
        public static AuctionManager Instance { get; private set; }

        [System.Serializable]
        public class AuctionLot
        {
            public string lotId;
            public string modelName;
            public int estimatedValue;
            public int currentBid;
            public int daysLeft;

            public bool CanBid(int amount) => amount > currentBid && amount <= estimatedValue * 2;
            public int ExpectedProfit => estimatedValue - currentBid;
        }

        [SerializeField] private int lotsPerDay = 3;
        private readonly List<AuctionLot> _lots = new List<AuctionLot>();
        public IReadOnlyList<AuctionLot> Lots => _lots;

        private void Awake()
        {
            if (Instance != null) { Destroy(gameObject); return; }
            Instance = this;
        }

        private void OnDestroy()
        {
            if (Instance == this) Instance = null;
        }

        private void OnEnable() => GameEvents.DayEnded += RollNewLots;
        private void OnDisable() => GameEvents.DayEnded -= RollNewLots;

        public void RollNewLots()
        {
            _lots.Clear();
            string[] models = { "Venture", "Hearth", "Courier", "Summit", "Metro", "Ridge" };
            for (int i = 0; i < lotsPerDay; i++)
            {
                int value = Random.Range(8000, 30000);
                _lots.Add(new AuctionLot
                {
                    lotId = "AUCTION-" + (i + 1),
                    modelName = models[Random.Range(0, models.Length)],
                    estimatedValue = value,
                    currentBid = Mathf.RoundToInt(value * Random.Range(0.5f, 0.8f)),
                    daysLeft = Random.Range(1, 4)
                });
            }
            GameEvents.PublishNotify("New auction lots available!");
        }

        public bool Bid(int lotIndex, int amount)
        {
            if (lotIndex < 0 || lotIndex >= _lots.Count) return false;
            var lot = _lots[lotIndex];
            if (!lot.CanBid(amount)) return false;
            if (GameManager.Instance != null && !GameManager.Instance.SpendCash(amount))
            {
                GameEvents.PublishNotify("Cannot afford that bid");
                return false;
            }
            lot.currentBid = amount;
            GameEvents.PublishNotify("Bid placed: $" + amount + " on " + lot.modelName);
            return true;
        }
    }
}
