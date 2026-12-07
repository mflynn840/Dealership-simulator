using UnityEngine;
using PineRidge.Economy;
using PineRidge.Vehicles;
using NUnit.Framework;

namespace PineRidge.Tests.EditMode
{
    public class EconomyManagerTests
    {
        private EconomyManager economy;

        [SetUp]
        public void SetUp()
        {
            var go = new GameObject("EconomyManager");
            economy = go.AddComponent<EconomyManager>();
        }

        [TearDown]
        public void TearDown()
        {
            Object.DestroyImmediate(GameObject.Find("EconomyManager"));
        }

        private VehicleInstance MakeVehicle(float condition, float odometer)
        {
            var def = ScriptableObject.CreateInstance<VehicleDefinition>();
            def.baseMarketValue = 20000;
            return new VehicleInstance { definition = def, condition = condition, odometer = odometer };
        }

        [Test]
        public void GetMarketValue_NullReturnsZero()
        {
            Assert.That(economy.GetMarketValue(null), Is.EqualTo(0));
        }

        [Test]
        public void GetMarketValue_PerfectConditionZeroMilesFullValue()
        {
            // conditionFactor = 0.5 + 1*0.5 = 1.0; mileageFactor = (100-0)/100 = 1.0
            var v = MakeVehicle(1f, 0f);
            Assert.That(economy.GetMarketValue(v), Is.EqualTo(20000));
        }

        [Test]
        public void GetMarketValue_ConditionFactorHalvesValue()
        {
            // condition 0 => factor 0.5 => 10000
            var v = MakeVehicle(0f, 0f);
            Assert.That(economy.GetMarketValue(v), Is.EqualTo(10000));
        }

        [Test]
        public void GetMarketValue_MileageReducesValue()
        {
            // odometer 50000 => mileageFactor = (100-50)/100 = 0.5
            var v = MakeVehicle(1f, 50000f);
            Assert.That(economy.GetMarketValue(v), Is.EqualTo(10000));
        }

        [Test]
        public void GetMarketValue_HighMileageFloorsAtZeroFactor()
        {
            // odometer 150000 => max(0, 100-150) = 0
            var v = MakeVehicle(1f, 150000f);
            Assert.That(economy.GetMarketValue(v), Is.EqualTo(0));
        }

        [Test]
        public void SetMarketMultiplier_ScalesValue()
        {
            economy.SetMarketMultiplier(1.2f);
            var v = MakeVehicle(1f, 0f);
            Assert.That(economy.GetMarketValue(v), Is.EqualTo(24000));
        }
    }
}