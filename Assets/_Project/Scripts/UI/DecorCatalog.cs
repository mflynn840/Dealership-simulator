using UnityEngine;
using PineRidge.Core;

namespace PineRidge.UI
{
    /// <summary>
    /// M3 décor system (plan "Build/decorate mode"): a catalogue of 20+ items
    /// across categories with comfort/professionalism/style/capacity/clutter
    /// effects. Items can be bought with cash; ownership grants small,
    /// transparent gameplay bonuses (customer wait tolerance, presentation).
    /// </summary>
    [ System.Serializable]
    public class DecorItem
    {
        public string id;
        public string name;
        public string category; // Lobby, Hospitality, Entertainment, Display, Office, Exterior, Comedy
        public int price;
        public float comfort;
        public float professionalism;
        public float brandStyle;
        public float capacity;
        public float clutter;
    }

    public static class DecorCatalog
    {
        private static System.Collections.Generic.List<DecorItem> items = new System.Collections.Generic.List<DecorItem>();
        private static System.Collections.Generic.HashSet<string> owned = new System.Collections.Generic.HashSet<string>();

        public static System.Collections.Generic.IReadOnlyList<DecorItem> All => items;
        public static bool IsOwned(string id) => owned.Contains(id);
        public static int OwnedCount => owned.Count;

        // Aggregate bonuses from owned items.
        public static float TotalComfort()
        {
            float t = 0f;
            foreach (var i in items) if (owned.Contains(i.id)) t += i.comfort;
            return t;
        }

        public static float TotalProfessionalism()
        {
            float t = 0f;
            foreach (var i in items) if (owned.Contains(i.id)) t += i.professionalism;
            return t;
        }

        public static float TotalBrandStyle()
        {
            float t = 0f;
            foreach (var i in items) if (owned.Contains(i.id)) t += i.brandStyle;
            return t;
        }

        public static float TotalCapacity()
        {
            float t = 0f;
            foreach (var i in items) if (owned.Contains(i.id)) t += i.capacity;
            return t;
        }

        public static float TotalClutter()
        {
            float t = 0f;
            foreach (var i in items) if (owned.Contains(i.id)) t += i.clutter;
            return t;
        }

        public static Result<bool> Buy(string id)
        {
            var item = items.Find(i => i.id == id);
            if (item == null) return Result<bool>.Fail("Unknown item");
            if (owned.Contains(id)) return Result<bool>.Fail("Already owned");
            var gm = GameManager.Instance;
            if (gm == null || gm.CurrentCash < item.price)
                return Result<bool>.Fail("Not enough cash: $" + item.price.ToString("N0"));
            gm.AddCash(-item.price);
            owned.Add(id);
            GameEvents.PublishNotify("Bought " + item.name + " (-$" + item.price.ToString("N0") + ")");
            return Result<bool>.Ok(true, "Bought " + item.name);
        }

        public static void SeedDefaultCatalog()
        {
            if (items.Count > 0) return;
            items.Add(new DecorItem { id = "lobby_chair", name = "Lobby Chair", category = "Lobby", price = 250, comfort = 2f, professionalism = 1f });
            items.Add(new DecorItem { id = "lobby_couch", name = "Lounge Couch", category = "Lobby", price = 800, comfort = 5f, professionalism = 2f });
            items.Add(new DecorItem { id = "lobby_rug", name = "Welcoming Rug", category = "Lobby", price = 300, comfort = 1.5f, brandStyle = 1f });
            items.Add(new DecorItem { id = "lobby_plant", name = "Potted Fern", category = "Lobby", price = 120, comfort = 1f, professionalism = 0.5f });
            items.Add(new DecorItem { id = "lobby_table", name = "Coffee Table", category = "Lobby", price = 200, comfort = 1.5f });
            items.Add(new DecorItem { id = "hosp_coffee", name = "Coffee Station", category = "Hospitality", price = 600, comfort = 2.5f, capacity = 1f });
            items.Add(new DecorItem { id = "hosp_vending", name = "Vending Machine", category = "Hospitality", price = 700, comfort = 2f, capacity = 1f });
            items.Add(new DecorItem { id = "hosp_snack", name = "Snack Bar", category = "Hospitality", price = 1200, comfort = 4f, capacity = 2f });
            items.Add(new DecorItem { id = "ent_tv", name = "Wall TV", category = "Entertainment", price = 500, comfort = 2f, capacity = 1f });
            items.Add(new DecorItem { id = "ent_kids", name = "Kids Corner", category = "Entertainment", price = 900, comfort = 3f, capacity = 2f });
            items.Add(new DecorItem { id = "ent_arcade", name = "Arcade Cabinet", category = "Entertainment", price = 650, comfort = 2.5f, brandStyle = 1f, capacity = 1f });
            items.Add(new DecorItem { id = "ent_fishtank", name = "Fish Tank", category = "Entertainment", price = 400, comfort = 2f, brandStyle = 1f });
            items.Add(new DecorItem { id = "disp_podium", name = "Display Podium", category = "Display", price = 350, professionalism = 2f, capacity = 1f });
            items.Add(new DecorItem { id = "disp_lighting", name = "Spotlight Rig", category = "Display", price = 800, professionalism = 3f, brandStyle = 1f });
            items.Add(new DecorItem { id = "disp_banner", name = "Brand Banners", category = "Display", price = 300, brandStyle = 2f });
            items.Add(new DecorItem { id = "disp_pricestands", name = "Price Stands", category = "Display", price = 150, professionalism = 1f });
            items.Add(new DecorItem { id = "off_pc", name = "Office PC", category = "Office", price = 900, professionalism = 2f, capacity = 1f });
            items.Add(new DecorItem { id = "off_printer", name = "Printer", category = "Office", price = 300, professionalism = 1f });
            items.Add(new DecorItem { id = "off_cabinet", name = "Filing Cabinet", category = "Office", price = 250, professionalism = 1f, capacity = 1f });
            items.Add(new DecorItem { id = "off_whiteboard", name = "Whiteboard", category = "Office", price = 200, professionalism = 1.5f });
            items.Add(new DecorItem { id = "ext_flags", name = "Flag Row", category = "Exterior", price = 400, brandStyle = 2f, capacity = 1f });
            items.Add(new DecorItem { id = "ext_lights", name = "Lot Lights", category = "Exterior", price = 550, professionalism = 1.5f, capacity = 1f });
            items.Add(new DecorItem { id = "ext_benches", name = "Lot Benches", category = "Exterior", price = 350, comfort = 1.5f, capacity = 1f });
            items.Add(new DecorItem { id = "ext_landscaping", name = "Landscaping", category = "Exterior", price = 1000, brandStyle = 2f, professionalism = 1f });
            items.Add(new DecorItem { id = "ext_arch", name = "Entrance Arch", category = "Exterior", price = 1500, brandStyle = 3f, capacity = 1f });
            items.Add(new DecorItem { id = "com_giantkey", name = "Giant Car Key", category = "Comedy", price = 700, brandStyle = 3f, clutter = 1f });
            items.Add(new DecorItem { id = "com_robot", name = "Robot Greeter", category = "Comedy", price = 2000, brandStyle = 4f, clutter = 1f });
            items.Add(new DecorItem { id = "com_airwall", name = "Air-Freshener Wall", category = "Comedy", price = 450, brandStyle = 1.5f, clutter = 1.5f });
        }

        public static void ResetForTesting()
        {
            items.Clear();
            owned.Clear();
        }
    }
}