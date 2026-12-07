using System.Collections.Generic;
using UnityEngine;

namespace PineRidge.Customers
{
    /// <summary>
    /// ScriptableObject definition of a customer archetype (M3).
    /// Drives budget, preferred class, needs and spawn weighting.
    /// </summary>
    [CreateAssetMenu(fileName = "CustomerArchetypeDef", menuName = "Pine Ridge/Customer Archetype")]
    public class CustomerArchetypeDef : ScriptableObject
    {
        public string id;
        public string displayName;
        [TextArea] public string description;
        public int budgetMin = 8000;
        public int budgetMax = 25000;
        public string preferredClass = "any";
        [Tooltip("Relative spawn weight when picking a random archetype.")]
        public int weight = 10;
        public string[] needs = new string[0];
        public string[] personalityTags = new string[0];
        [Range(0.2f, 1f)] public float patienceMultiplier = 1f;
        [Range(0.2f, 1f)] public float trustMultiplier = 1f;
    }
}