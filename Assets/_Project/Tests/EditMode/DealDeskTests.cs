using UnityEngine;
using PineRidge.Core;
using PineRidge.Vehicles;
using PineRidge.Customers;
using PineRidge.Sales;
using NUnit.Framework;

namespace PineRidge.Tests.EditMode
{
    public class DealDeskTests
    {
        private DealDesk desk;

        [SetUp]
        public void SetUp()
        {
            var go = new GameObject("DealDesk");
            desk = go.AddComponent<DealDesk>();
        }

        [TearDown]
        public void TearDown()
        {
            Object.DestroyImmediate(GameObject.Find("DealDesk"));
        }

        private VehicleDefinition Def(string cls = "Sedan")
        {
            var def = ScriptableObject.CreateInstance<VehicleDefinition>();
            def.vehicleClass = cls;
            def.baseMarketValue = 18000;
            return def;
        }

        private CustomerInstance Cust(int min = 8000, int max = 25000, string cls = null)
        {
            return new CustomerInstance { budgetMin = min, budgetMax = max, preferredClass = cls };
        }

        [Test]
        public void FitScore_BaseIsFifty()
        {
            var v = new VehicleInstance { definition = Def("SUV"), listPrice = 5000, condition = 0.5f, daysInStock = 0 };
            var c = Cust(cls: "Sedan");
            // no class match, price below budget min, poor condition, fresh stock
            Assert.That(desk.CalculateFitScore(v, c), Is.EqualTo(50));
        }

        [Test]
        public void FitScore_ClassMatchAddsTwenty()
        {
            var v = new VehicleInstance { definition = Def("Sedan"), listPrice = 5000, condition = 0.5f, daysInStock = 0 };
            var c = Cust(cls: "Sedan");
            Assert.That(desk.CalculateFitScore(v, c), Is.EqualTo(70));
        }

        [Test]
        public void FitScore_BudgetRangeAddsTwenty()
        {
            var v = new VehicleInstance { definition = Def("Sedan"), listPrice = 18000, condition = 0.5f, daysInStock = 0 };
            var c = Cust(min: 10000, max: 25000, cls: "SUV");
            Assert.That(desk.CalculateFitScore(v, c), Is.EqualTo(70));
        }

        [Test]
        public void FitScore_GoodConditionAndAgedStockAddFives()
        {
            var v = new VehicleInstance { definition = Def("Sedan"), listPrice = 18000, condition = 0.8f, daysInStock = 45 };
            var c = Cust(cls: "Sedan");
            // 50 + 20 (class) + 20 (budget) + 5 (condition) + 5 (aged) = 100
            Assert.That(desk.CalculateFitScore(v, c), Is.EqualTo(100));
        }

        [Test]
        public void FitScore_ClampedToHundred()
        {
            var v = new VehicleInstance { definition = Def("Sedan"), listPrice = 18000, condition = 0.9f, daysInStock = 60 };
            var c = Cust(cls: "Sedan");
            Assert.That(desk.CalculateFitScore(v, c), Is.LessThanOrEqualTo(100));
        }

        [Test]
        public void FitScore_NullInputsReturnZero()
        {
            Assert.That(desk.CalculateFitScore(null, Cust()), Is.EqualTo(0));
            Assert.That(desk.CalculateFitScore(new VehicleInstance(), null), Is.EqualTo(0));
        }

        [Test]
        public void AttemptSale_FailsWithoutVehicleOrCustomer()
        {
            Assert.That(desk.AttemptSale(null, Cust(), 15000).Success, Is.False);
            var v = new VehicleInstance { definition = Def(), status = VehicleSaleStatus.ReadyForSale };
            Assert.That(desk.AttemptSale(v, null, 15000).Success, Is.False);
        }

        [Test]
        public void AttemptSale_FailsWhenVehicleNotReady()
        {
            var v = new VehicleInstance { definition = Def(), status = VehicleSaleStatus.InReconditioning };
            var r = desk.AttemptSale(v, Cust(), 15000);
            Assert.That(r.Success, Is.False);
            Assert.That(r.Message, Does.Contain("not ready"));
        }

        [Test]
        public void AttemptSale_FailsWhenPriceFarAboveBudget()
        {
            var v = new VehicleInstance { definition = Def(), status = VehicleSaleStatus.ReadyForSale };
            var r = desk.AttemptSale(v, Cust(min: 8000, max: 10000), 20000);
            Assert.That(r.Success, Is.False);
        }
    }
}