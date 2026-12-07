using System.Collections.Generic;
using UnityEngine;
using PineRidge.Core;

namespace PineRidge.Customers
{
    public class CustomerService : MonoBehaviour
    {
        public static CustomerService Instance { get; private set; }

        private readonly List<CustomerInstance> activeCustomers = new List<CustomerInstance>();
        public IReadOnlyList<CustomerInstance> ActiveCustomers => activeCustomers;

        private void Awake()
        {
            if (Instance != null) { Destroy(gameObject); return; }
            Instance = this;
            DontDestroyOnLoad(gameObject);
        }

        public CustomerInstance SpawnCustomer(string archetype, string name)
        {
            return SpawnCustomer(archetype, name, null);
        }

        public CustomerInstance SpawnCustomer(string archetype, string name, CustomerArchetypeDef def)
        {
            int budgetMin = 8000;
            int budgetMax = 25000;
            float trust = 0.5f;
            float patience = 1f;
            string preferredClass = "any";
            string[] needs = new string[0];
            if (def != null)
            {
                budgetMin = def.budgetMin;
                budgetMax = def.budgetMax;
                preferredClass = def.preferredClass;
                needs = def.needs ?? new string[0];
                trust = Mathf.Clamp01(0.5f * def.trustMultiplier * 2f);
                patience = def.patienceMultiplier;
            }
            var c = new CustomerInstance
            {
                customerId = "CUST-" + (activeCustomers.Count + 1).ToString("D3"),
                displayName = name,
                archetype = archetype,
                budgetMin = budgetMin,
                budgetMax = budgetMax,
                trust = trust,
                patience = patience,
                preferredClass = preferredClass,
                needs = needs,
                state = CustomerJourneyState.Arrived,
                mood = CustomerMood.Excited
            };
            activeCustomers.Add(c);
            GameEvents.PublishCustomerArrived(c);
            string flavor = def != null ? def.displayName : archetype;
            GameEvents.PublishNotify(name + " (" + flavor + ") arrived at the dealership!");
            return c;
        }

        public void AdvanceState(CustomerInstance c, CustomerJourneyState newState)
        {
            if (c == null) return;
            c.state = newState;
        }

        public CustomerInstance FindCustomer(string customerId)
        {
            return activeCustomers.Find(c => c.customerId == customerId);
        }

        public void RemoveCustomer(CustomerInstance c)
        {
            activeCustomers.Remove(c);
        }
    }
}