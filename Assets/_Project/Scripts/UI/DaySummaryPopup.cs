using UnityEngine;
using UnityEngine.UI;
using PineRidge.Core;

namespace PineRidge.UI
{
    /// <summary>
    /// End-of-day report popup. Shows cash, expenses and profit, then lets
    /// the player start the next day. Subscribes to GameEvents.DayEnded.
    /// </summary>
    public class DaySummaryPopup : MonoBehaviour
    {
        [SerializeField] private Economy.EconomyManager economy;

        [Header("UI References")]
        [SerializeField] private GameObject popupRoot;
        [SerializeField] private Text titleText;
        [SerializeField] private Text revenueText;
        [SerializeField] private Text expensesText;
        [SerializeField] private Text profitText;
        [SerializeField] private Button continueButton;

        private void Start()
        {
            if (popupRoot != null) popupRoot.SetActive(false);
            if (continueButton != null) continueButton.onClick.AddListener(OnContinue);
            GameEvents.DayEnded += OnDayEnded;
        }

        private void OnDestroy()
        {
            GameEvents.DayEnded -= OnDayEnded;
            if (continueButton != null) continueButton.onClick.RemoveListener(OnContinue);
        }

        private void OnDayEnded()
        {
            ShowSummary();
        }

        public void ShowSummary()
        {
            var gm = GameManager.Instance;
            int cash = gm != null ? gm.CurrentCash : 0;
            if (popupRoot != null) popupRoot.SetActive(true);
            int day = GameClock.Instance != null ? GameClock.Instance.DayNumber : 1;
            if (titleText != null) titleText.text = "Day " + day + " Complete";
            if (revenueText != null) revenueText.text = "Cash on hand: $" + cash.ToString("N0");
            if (expensesText != null) expensesText.text = "Daily expenses processed";
            if (profitText != null)
            {
                int profit = Economy.EconomyManager.Instance != null ? Economy.EconomyManager.Instance.LastDayProfit : 0;
                profitText.text = (profit >= 0 ? "Profit: $" : "Loss: $") + Mathf.Abs(profit).ToString("N0");
            }
        }

        private void OnContinue()
        {
            if (popupRoot != null) popupRoot.SetActive(false);
            var econ = economy != null ? economy : Economy.EconomyManager.Instance;
            if (econ != null) econ.ProcessDailyExpenses();
            int day = GameClock.Instance != null ? GameClock.Instance.DayNumber : 1;
        }
    }
}