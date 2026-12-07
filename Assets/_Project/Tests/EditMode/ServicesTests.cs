using UnityEngine;
using PineRidge.Core;
using PineRidge.Customers;
using PineRidge.Inventory;
using PineRidge.Vehicles;
using NUnit.Framework;

namespace PineRidge.Tests.EditMode
{
    public class CustomerServiceTests
    {
        [TearDown]
        public void TearDown()
        {
            var go = GameObject.Find("CustomerService");
            if (go != null) Object.DestroyImmediate(go);
        }

        private CustomerService NewService()
        {
            var go = new GameObject("CustomerService");
            return go.AddComponent<CustomerService>();
        }

        [Test]
        public void SpawnCustomer_AddsToActiveList()
        {
            var svc = NewService();
            var c = svc.SpawnCustomer("first_time_buyer", "Alex Smith");
            Assert.That(svc.ActiveCustomers.Count, Is.EqualTo(1));
            Assert.That(c.displayName, Is.EqualTo("Alex Smith"));
            Assert.That(c.state, Is.EqualTo(CustomerJourneyState.Arrived));
        }

        [Test]
        public void AdvanceState_UpdatesJourneyState()
        {
            var svc = NewService();
            var c = svc.SpawnCustomer("family", "Jordan Brown");
            svc.AdvanceState(c, CustomerJourneyState.Negotiating);
            Assert.That(c.state, Is.EqualTo(CustomerJourneyState.Negotiating));
        }

        [Test]
        public void AdvanceState_NullIsSafe()
        {
            var svc = NewService();
            Assert.DoesNotThrow(() => svc.AdvanceState(null, CustomerJourneyState.Completed));
        }

        [Test]
        public void FindCustomer_ByCustomerId()
        {
            var svc = NewService();
            var c = svc.SpawnCustomer("budget_shopper", "Sam Riley");
            Assert.That(svc.FindCustomer(c.customerId), Is.SameAs(c));
            Assert.That(svc.FindCustomer("nope"), Is.Null);
        }

        [Test]
        public void RemoveCustomer_TakesFromActiveList()
        {
            var svc = NewService();
            var c = svc.SpawnCustomer("enthusiast", "Casey Morgan");
            svc.RemoveCustomer(c);
            Assert.That(svc.ActiveCustomers.Count, Is.EqualTo(0));
        }
    }

    public class InventoryServiceTests
    {
        [TearDown]
        public void TearDown()
        {
            var go = GameObject.Find("InventoryService");
            if (go != null) Object.DestroyImmediate(go);
        }

        private InventoryService NewService()
        {
            var go = new GameObject("InventoryService");
            return go.AddComponent<InventoryService>();
        }

        private VehicleDefinition Def()
        {
            var def = ScriptableObject.CreateInstance<VehicleDefinition>();
            def.modelId = "test";
            def.modelName = "Testmobile";
            def.baseMarketValue = 18000;
            def.defaultPaint = Color.red;
            return def;
        }

        [Test]
        public void AddVehicle_DefaultsAreSensible()
        {
            var inv = NewService();
            var v = inv.AddVehicle(Def(), 12000);
            Assert.That(inv.Vehicles.Count, Is.EqualTo(1));
            Assert.That(v.stockNumber, Does.StartWith("STK-"));
            Assert.That(v.listPrice, Is.EqualTo(18000));
            Assert.That(v.status, Is.EqualTo(VehicleSaleStatus.ReadyForSale));
            Assert.That(v.paintColor, Is.EqualTo(Color.red));
            Assert.That(v.condition, Is.InRange(0.6f, 0.95f));
        }

        [Test]
        public void AddVehicle_ExplicitStockNumberRespected()
        {
            var inv = NewService();
            var v = inv.AddVehicle(Def(), 12000, "STK-CUSTOM");
            Assert.That(v.stockNumber, Is.EqualTo("STK-CUSTOM"));
        }

        [Test]
        public void SellVehicle_MarksDeliveredAndReturnsTrue()
        {
            var inv = NewService();
            var v = inv.AddVehicle(Def(), 12000);
            Assert.That(inv.SellVehicle(v.stockNumber, 18000), Is.True);
            Assert.That(v.status, Is.EqualTo(VehicleSaleStatus.DeliveredToBuyer));
        }

        [Test]
        public void SellVehicle_UnknownStockReturnsFalse()
        {
            var inv = NewService();
            Assert.That(inv.SellVehicle("STK-NOPE", 18000), Is.False);
        }
    }
}