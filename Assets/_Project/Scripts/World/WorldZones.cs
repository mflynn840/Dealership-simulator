using UnityEngine;

namespace PineRidge.World
{
    /// <summary>
    /// M5 world zones: named trigger regions around the dealership map
    /// (Showroom, Lot, Service Bay, Office) that publish zone-enter events
    /// for HUD/tutorial hints. Pure zone matching is testable.
    /// </summary>
    public class WorldZones : MonoBehaviour
    {
        [System.Serializable]
        public class Zone
        {
            public string name;
            public Vector3 center;
            public Vector3 size;

            public bool Contains(Vector3 point) =>
                Mathf.Abs(point.x - center.x) <= size.x * 0.5f &&
                Mathf.Abs(point.y - center.y) <= size.y * 0.5f &&
                Mathf.Abs(point.z - center.z) <= size.z * 0.5f;
        }

        [SerializeField] private Zone[] zones = new Zone[0];
        public Zone[] Zones => zones;

        public string ZoneAt(Vector3 point)
        {
            foreach (var z in zones)
                if (z.Contains(point)) return z.name;
            return "Grounds";
        }
    }
}
