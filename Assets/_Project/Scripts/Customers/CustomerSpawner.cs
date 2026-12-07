using UnityEngine;
using PineRidge.Core;

namespace PineRidge.Customers
{
    /// <summary>
    /// Periodically spawns customers. When archetype definitions are provided,
    /// picks weighted-random among them and applies budget/class/needs/trust
    /// from the definition (M3). Otherwise falls back to plain string archetypes.
    /// </summary>
    public class CustomerSpawner : MonoBehaviour
    {
        [SerializeField] private float spawnIntervalSeconds = 45f;
        [SerializeField] private float minSpawnDelay = 20f;
        [SerializeField] private int maxActiveCustomers = 6;
        [SerializeField] private string[] firstNames = { "Alex", "Jordan", "Sam", "Riley", "Casey", "Morgan", "Taylor", "Quinn" };
        [SerializeField] private string[] lastNames = { "Smith", "Johnson", "Brown", "Garcia", "Miller", "Davis", "Wilson", "Moore" };
        [SerializeField] private string[] archetypes = { "first_time_buyer", "enthusiast", "family", "professional", "budget_shopper" };
        [Tooltip("Optional archetype ScriptableObjects; when set, these drive spawns.")]
        [SerializeField] private CustomerArchetypeDef[] archetypeDefs = new CustomerArchetypeDef[0];

        private float nextSpawnTime;

        private void Start()
        {
            ScheduleNextSpawn();
        }

        private void Update()
        {
            if (Time.time >= nextSpawnTime && CustomerService.Instance != null)
            {
                if (CustomerService.Instance.ActiveCustomers.Count < maxActiveCustomers)
                {
                    var name = firstNames[Random.Range(0, firstNames.Length)] + " " + lastNames[Random.Range(0, lastNames.Length)];
                    if (archetypeDefs != null && archetypeDefs.Length > 0)
                    {
                        var def = PickWeighted(archetypeDefs);
                        if (def != null)
                        {
                            CustomerService.Instance.SpawnCustomer(def.id, name, def);
                            ScheduleNextSpawn();
                            return;
                        }
                    }
                    var archetype = archetypes[Random.Range(0, archetypes.Length)];
                    CustomerService.Instance.SpawnCustomer(archetype, name);
                }
                ScheduleNextSpawn();
            }
        }

        private CustomerArchetypeDef PickWeighted(CustomerArchetypeDef[] defs)
        {
            int total = 0;
            foreach (var d in defs) if (d != null) total += Mathf.Max(1, d.weight);
            if (total <= 0) return null;
            int roll = Random.Range(0, total);
            foreach (var d in defs)
            {
                if (d == null) continue;
                roll -= Mathf.Max(1, d.weight);
                if (roll < 0) return d;
            }
            return defs[Random.Range(0, defs.Length)];
        }

        private void ScheduleNextSpawn()
        {
            nextSpawnTime = Time.time + Random.Range(minSpawnDelay, spawnIntervalSeconds);
        }
    }
}