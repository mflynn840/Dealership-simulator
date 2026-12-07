using UnityEngine;

namespace PineRidge.Customers
{
    [System.Serializable]
    public class CustomerInstance
    {
        public string customerId;
        public string displayName;
        public string archetype;
        public int budgetMin = 8000;
        public int budgetMax = 25000;
        public Core.CustomerJourneyState state = Core.CustomerJourneyState.Lead;
        public Core.CustomerMood mood = Core.CustomerMood.Comfortable;
        public float trust = 0.5f;
        public float patience = 1f;
        public string preferredClass;
        public string[] needs = new string[0];
        public bool hasTradeIn;
        public string tradeInModel;
    }

    [System.Serializable]
    public class CustomerArchetype
    {
        public string id;
        public string displayName;
        public int budgetMin = 8000;
        public int budgetMax = 25000;
        public string preferredClass;
        public string[] needs;
    }
}