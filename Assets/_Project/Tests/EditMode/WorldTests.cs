using NUnit.Framework;
using UnityEngine;
using PineRidge.Core;
using PineRidge.World;

namespace PineRidge.Tests.EditMode
{
    public class WorldTests
    {
        [Test]
        public void AuctionLot_CanBid_HigherThanCurrent()
        {
            var lot = new AuctionManager.AuctionLot
            {
                lotId = "AUCTION-1",
                modelName = "Venture",
                estimatedValue = 10000,
                currentBid = 6000,
                daysLeft = 2
            };
            Assert.IsTrue(lot.CanBid(7000));
            Assert.IsFalse(lot.CanBid(6000));
            Assert.IsFalse(lot.CanBid(5000));
        }

        [Test]
        public void AuctionLot_CanBid_RejectsAboveTwiceValue()
        {
            var lot = new AuctionManager.AuctionLot
            {
                lotId = "AUCTION-2",
                modelName = "Metro",
                estimatedValue = 10000,
                currentBid = 5000,
                daysLeft = 1
            };
            Assert.IsTrue(lot.CanBid(20000));
            Assert.IsFalse(lot.CanBid(20001));
        }

        [Test]
        public void AuctionLot_ExpectedProfit()
        {
            var lot = new AuctionManager.AuctionLot
            {
                lotId = "AUCTION-3",
                modelName = "Ridge",
                estimatedValue = 15000,
                currentBid = 9000,
                daysLeft = 3
            };
            Assert.AreEqual(6000, lot.ExpectedProfit);
        }

        [Test]
        public void WorldZone_Contains_PointInsideBox()
        {
            var zone = new WorldZones.Zone
            {
                name = "Showroom",
                center = new UnityEngine.Vector3(0f, 0f, 0f),
                size = new UnityEngine.Vector3(10f, 4f, 10f)
            };
            Assert.IsTrue(zone.Contains(new UnityEngine.Vector3(4f, 1f, 4f)));
            Assert.IsTrue(zone.Contains(new UnityEngine.Vector3(-5f, 0f, 0f)));
            Assert.IsFalse(zone.Contains(new UnityEngine.Vector3(6f, 0f, 0f)));
            Assert.IsFalse(zone.Contains(new UnityEngine.Vector3(0f, 3f, 0f)));
        }

        [Test]
        public void WorldZone_ZoneAt_ReturnsGroundsOutside()
        {
            var wz = new GameObject("zones").AddComponent<WorldZones>();
            var zonesField = typeof(WorldZones).GetField("zones", System.Reflection.BindingFlags.NonPublic | System.Reflection.BindingFlags.Instance);
            var zone = new WorldZones.Zone
            {
                name = "Office",
                center = new UnityEngine.Vector3(10f, 0f, 0f),
                size = new UnityEngine.Vector3(6f, 4f, 6f)
            };
            zonesField.SetValue(wz, new[] { zone });
            Assert.AreEqual("Office", wz.ZoneAt(new UnityEngine.Vector3(10f, 0f, 0f)));
            Assert.AreEqual("Grounds", wz.ZoneAt(new UnityEngine.Vector3(-20f, 0f, 0f)));
            UnityEngine.Object.DestroyImmediate(wz.gameObject);
        }
    }
}
