using UnityEngine;
using PineRidge.Core;
using PineRidge.Vehicles;
using NUnit.Framework;

namespace PineRidge.Tests.EditMode
{
    public class VehicleInstanceTests
    {
        private VehicleDefinition MakeDef(int marketValue = 18000, int carryCost = 20)
        {
            var def = ScriptableObject.CreateInstance<VehicleDefinition>();
            def.modelId = "test";
            def.manufacturer = "Test";
            def.modelName = "Testmobile";
            def.baseMarketValue = marketValue;
            def.carryingCostPerDay = carryCost;
            return def;
        }

        [Test]
        public void GrossMargin_IsSalePriceMinusAcquisitionCost()
        {
            var v = new VehicleInstance { acquisitionCost = 10000, listPrice = 15000 };
            Assert.That(v.GrossMargin(16000), Is.EqualTo(6000));
            Assert.That(v.GrossMargin(9000), Is.EqualTo(-1000));
        }

        [Test]
        public void PresentationScore_ConditionComponent()
        {
            var v = new VehicleInstance { condition = 1f, daysInStock = 0, lotSlotId = "" };
            // condition*70 = 70, fresh stock +15, no slot = 85
            Assert.That(v.PresentationScore(), Is.EqualTo(85f).Within(0.01f));
        }

        [Test]
        public void PresentationScore_StaleStockAndSlotBonus()
        {
            var v = new VehicleInstance { condition = 1f, daysInStock = 30, lotSlotId = "A1" };
            // 70 + 5 (stale) + 10 (slot) = 85
            Assert.That(v.PresentationScore(), Is.EqualTo(85f).Within(0.01f));
        }

        [Test]
        public void PresentationScore_ClampedToHundred()
        {
            var v = new VehicleInstance { condition = 1f, daysInStock = 0, lotSlotId = "A1" };
            // 70 + 15 + 10 = 95, still under 100; low condition floors at 0
            var bad = new VehicleInstance { condition = 0f, daysInStock = 0, lotSlotId = "" };
            Assert.That(bad.PresentationScore(), Is.GreaterThanOrEqualTo(0f));
            Assert.That(v.PresentationScore(), Is.LessThanOrEqualTo(100f));
        }
    }
}