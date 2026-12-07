using UnityEngine;
using PineRidge.Core;

namespace PineRidge.Customers
{
    public class CustomerSpawner : MonoBehaviour
    {
        [SerializeField] private float spawnIntervalSeconds = 45f;
        [SerializeField] private float minSpawnDelay = 20f;
        [SerializeField] private int maxActiveCustomers = 6;
        [SerializeField] private string[] firstNames = { "Alex", "Jordan", "Sam", "Riley", "Casey", "Morgan", "Taylor", "Quinn" };
        [SerializeField] private string[] lastNames = { "Smith", "Johnson", "Brown", "Garcia", "Miller", "Davis", "Wilson", "Moore" };
        [SerializeField] private string[] archetypes = { "first_time_buyer", "enthusiast", "family", "professional", "budget_shopper" };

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
                    var archetype = archetypes[Random.Range(0, archetypes.Length)];
                    CustomerService.Instance.SpawnCustomer(archetype, name);
                }
                ScheduleNextSpawn();
            }
        }

        private void ScheduleNextSpawn()
        {
            nextSpawnTime = Time.time + Random.Range(minSpawnDelay, spawnIntervalSeconds);
        }
    }
}