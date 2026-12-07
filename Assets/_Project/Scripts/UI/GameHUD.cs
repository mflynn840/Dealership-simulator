using UnityEngine;
using UnityEngine.UI;
using PineRidge.Core;

namespace PineRidge.UI
{
    public class GameHUD : MonoBehaviour
    {
        [Header("UI References")]
        [SerializeField] private Text cashText;
        [SerializeField] private Text reputationText;
        [SerializeField] private Text timeText;
        [SerializeField] private Text dayText;
        [SerializeField] private GameObject notificationPanel;
        [SerializeField] private Text notificationText;

        private void Start()
        {
            GameEvents.Notify += OnNotify;
            GameEvents.CashChanged += OnCashChanged;
            GameEvents.ReputationChanged += OnReputationChanged;
            UpdateAllUI();
        }

        private void OnDestroy()
        {
            GameEvents.Notify -= OnNotify;
            GameEvents.CashChanged -= OnCashChanged;
            GameEvents.ReputationChanged -= OnReputationChanged;
        }

        private void Update()
        {
            if (GameClock.Instance != null && timeText != null)
            {
                timeText.text = GameClock.Instance.GetFormattedTime();
                dayText.text = "Day " + GameClock.Instance.DayNumber;
            }
        }

        private void OnNotify(string message)
        {
            if (notificationPanel != null)
            {
                notificationPanel.SetActive(true);
                if (notificationText != null) notificationText.text = message;
                Invoke(nameof(HideNotification), 3f);
            }
        }

        private void HideNotification()
        {
            if (notificationPanel != null) notificationPanel.SetActive(false);
        }

        private void OnCashChanged(int cash)
        {
            if (cashText != null) cashText.text = "Cash: $" + cash.ToString("N0");
        }

        private void OnReputationChanged(int rep)
        {
            if (reputationText != null) reputationText.text = "Rep: " + rep + "/100";
        }

        private void UpdateAllUI()
        {
            if (GameManager.Instance != null)
            {
                OnCashChanged(GameManager.Instance.CurrentCash);
                OnReputationChanged(GameManager.Instance.Reputation);
            }
        }
    }
}