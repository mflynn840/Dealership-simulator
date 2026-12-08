using UnityEngine;
using UnityEngine.SceneManagement;
using PineRidge.Core;

namespace PineRidge.Core
{
    public class Bootstrap : MonoBehaviour
    {
        [SerializeField] private string mainSceneName = "Dealership";

        private void Awake()
        {
            // Create core services
            if (GameManager.Instance == null)
            {
                var gmGo = new GameObject("GameManager");
                gmGo.AddComponent<GameManager>();
            }

            if (GameClock.Instance == null)
            {
                var clockGo = new GameObject("GameClock");
                clockGo.AddComponent<GameClock>();
            }

            if (Inventory.InventoryService.Instance == null)
            {
                var invGo = new GameObject("InventoryService");
                invGo.AddComponent<Inventory.InventoryService>();
            }

            if (Customers.CustomerService.Instance == null)
            {
                var custGo = new GameObject("CustomerService");
                custGo.AddComponent<Customers.CustomerService>();
            }

            if (Economy.EconomyManager.Instance == null)
            {
                var econGo = new GameObject("EconomyManager");
                econGo.AddComponent<Economy.EconomyManager>();
            }

            if (Employees.EmployeeService.Instance == null)
            {
                var empGo = new GameObject("EmployeeService");
                empGo.AddComponent<Employees.EmployeeService>();
            }

            if (World.WeatherManager.Instance == null)
            {
                var weatherGo = new GameObject("WeatherManager");
                weatherGo.AddComponent<World.WeatherManager>();
            }

            if (World.AuctionManager.Instance == null)
            {
                var auctionGo = new GameObject("AuctionManager");
                auctionGo.AddComponent<World.AuctionManager>();
            }

            if (Marketing.MarketingManager.Instance == null)
            {
                var mktGo = new GameObject("MarketingManager");
                mktGo.AddComponent<Marketing.MarketingManager>();
            }

            if (Tutorial.TutorialSystem.Instance == null)
            {
                var tutGo = new GameObject("TutorialSystem");
                tutGo.AddComponent<Tutorial.TutorialSystem>();
            }

            if (UI.AudioFeedback.Instance == null)
            {
                var audioGo = new GameObject("AudioFeedback");
                audioGo.AddComponent<UI.AudioFeedback>();
            }

            // Load main scene
            if (!string.IsNullOrEmpty(mainSceneName))
            {
                SceneManager.LoadScene(mainSceneName);
            }
        }
    }
}