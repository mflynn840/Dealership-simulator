using System.Collections.Generic;
using UnityEngine;
using PineRidge.Core;

namespace PineRidge.Marketing
{
    /// <summary>
    /// M5 marketing campaigns: spend cash to run a campaign that boosts
    /// customer arrival rate and reputation for the rest of the day.
    /// </summary>
    public class MarketingManager : MonoBehaviour
    {
        public static MarketingManager Instance { get; private set; }

        [System.Serializable]
        public class Campaign
        {
            public string name;
            public int cost;
            [Range(0f, 1f)] public float arrivalBoost;
            public int reputationGain;
        }

        [SerializeField] private List<Campaign> campaigns = new List<Campaign>
        {
            new Campaign { name = "Local Radio Spots", cost = 300, arrivalBoost = 0.15f, reputationGain = 2 },
            new Campaign { name = "Social Media Push", cost = 600, arrivalBoost = 0.25f, reputationGain = 4 },
            new Campaign { name = "Car Show Sponsorship", cost = 1200, arrivalBoost = 0.4f, reputationGain = 8 },
        };

        public IReadOnlyList<Campaign> Campaigns => campaigns;
        public float ActiveArrivalBoost { get; private set; }

        private void Awake()
        {
            if (Instance != null) { Destroy(gameObject); return; }
            Instance = this;
        }

        private void OnDestroy()
        {
            if (Instance == this) Instance = null;
        }

        public bool RunCampaign(int index)
        {
            if (index < 0 || index >= campaigns.Count) return false;
            var c = campaigns[index];
            if (GameManager.Instance != null && !GameManager.Instance.SpendCash(c.cost))
            {
                GameEvents.PublishNotify("Cannot afford " + c.name);
                return false;
            }
            ActiveArrivalBoost += c.arrivalBoost;
            if (GameManager.Instance != null) GameManager.Instance.ChangeReputation(c.reputationGain);
            GameEvents.PublishNotify("Campaign running: " + c.name);
            return true;
        }

        private void OnEnable()
        {
            GameEvents.DayEnded += OnDayEnded;
        }

        private void OnDisable()
        {
            GameEvents.DayEnded -= OnDayEnded;
        }

        private void OnDayEnded()
        {
            ActiveArrivalBoost = 0f;
        }
    }
}