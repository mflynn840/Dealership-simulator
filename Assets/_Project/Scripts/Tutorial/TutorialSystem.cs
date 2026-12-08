using System.Collections.Generic;
using UnityEngine;
using PineRidge.Core;

namespace PineRidge.Tutorial
{
    /// <summary>
    /// M5/M6 tutorial: a lightweight step-based guide that walks new players
    /// through the first minutes (move, inspect a car, talk to a customer,
    /// open the computer, close a sale). Steps advance on game events or
    /// player actions and can be skipped. Pure step order is testable.
    /// </summary>
    public class TutorialSystem : MonoBehaviour
    {
        public static TutorialSystem Instance { get; private set; }

        [System.Serializable]
        public class TutorialStep
        {
            public string id;
            public string hint;
            public string triggerEvent; // GameEvents key that advances this step
        }

        [SerializeField] private List<TutorialStep> steps = new List<TutorialStep>
        {
            new TutorialStep { id = "move", hint = "Use WASD to walk around the dealership.", triggerEvent = "PlayerMoved" },
            new TutorialStep { id = "inspect", hint = "Walk up to a car and press E to inspect it.", triggerEvent = "VehicleInspected" },
            new TutorialStep { id = "customer", hint = "A customer arrived! Talk to them to start a sale.", triggerEvent = "CustomerArrived" },
            new TutorialStep { id = "computer", hint = "Use the dealership computer to order stock and check finances.", triggerEvent = "ComputerOpened" },
            new TutorialStep { id = "sale", hint = "Close your first sale at the deal desk.", triggerEvent = "VehicleSold" },
        };

        [SerializeField] private bool skipOnComplete = true;
        private int _currentStep;
        private bool _active = true;

        public bool IsActive => _active;
        public int CurrentStepIndex => _currentStep;
        public IReadOnlyList<TutorialStep> Steps => steps;

        public string CurrentHint =>
            _active && _currentStep < steps.Count ? steps[_currentStep].hint : null;

        private void Awake()
        {
            if (Instance != null) { Destroy(gameObject); return; }
            Instance = this;
        }

        private void OnDestroy()
        {
            if (Instance == this) Instance = null;
        }

        private void OnEnable()
        {
            GameEvents.Notify += OnNotify;
            GameEvents.CustomerArrived += _ => Advance("CustomerArrived");
            GameEvents.VehicleSold += _ => Advance("VehicleSold");
        }

        private void OnDisable()
        {
            GameEvents.Notify -= OnNotify;
            GameEvents.CustomerArrived -= _ => Advance("CustomerArrived");
            GameEvents.VehicleSold -= _ => Advance("VehicleSold");
        }

        private void OnNotify(string message)
        {
            if (message == "PlayerMoved") Advance("PlayerMoved");
            if (message == "VehicleInspected") Advance("VehicleInspected");
            if (message == "ComputerOpened") Advance("ComputerOpened");
        }

        public void Advance(string triggerEvent)
        {
            if (!_active || _currentStep >= steps.Count) return;
            if (steps[_currentStep].triggerEvent != triggerEvent) return;
            _currentStep++;
            if (_currentStep >= steps.Count && skipOnComplete)
            {
                _active = false;
                GameEvents.PublishNotify("Tutorial complete!");
            }
        }

        public void Skip()
        {
            _active = false;
            GameEvents.PublishNotify("Tutorial skipped.");
        }

        public void Restart()
        {
            _currentStep = 0;
            _active = true;
        }
    }
}
