using NUnit.Framework;
using UnityEngine;
using PineRidge.Tutorial;

namespace PineRidge.Tests.EditMode
{
    public class TutorialTests
    {
        [Test]
        public void Tutorial_AdvancesOnMatchingTrigger()
        {
            var go = new GameObject("tutorial");
            var tut = go.AddComponent<TutorialSystem>();

            tut.Advance("PlayerMoved");
            Assert.AreEqual(1, tut.CurrentStepIndex);

            tut.Advance("VehicleInspected");
            Assert.AreEqual(2, tut.CurrentStepIndex);

            tut.Advance("CustomerArrived");
            Assert.AreEqual(3, tut.CurrentStepIndex);

            tut.Advance("ComputerOpened");
            Assert.AreEqual(4, tut.CurrentStepIndex);

            tut.Advance("VehicleSold");
            Assert.IsFalse(tut.IsActive);

            Object.DestroyImmediate(go);
        }

        [Test]
        public void Tutorial_SkipDeactivates()
        {
            var go = new GameObject("tutorial2");
            var tut = go.AddComponent<TutorialSystem>();

            tut.Skip();
            Assert.IsFalse(tut.IsActive);

            Object.DestroyImmediate(go);
        }

        [Test]
        public void Tutorial_WrongTriggerDoesNotAdvance()
        {
            var go = new GameObject("tutorial3");
            var tut = go.AddComponent<TutorialSystem>();

            tut.Advance("VehicleSold");
            Assert.AreEqual(0, tut.CurrentStepIndex);

            Object.DestroyImmediate(go);
        }

        [Test]
        public void Tutorial_RestartResetsSteps()
        {
            var go = new GameObject("tutorial4");
            var tut = go.AddComponent<TutorialSystem>();

            tut.Advance("PlayerMoved");
            tut.Advance("VehicleInspected");
            tut.Restart();

            Assert.AreEqual(0, tut.CurrentStepIndex);
            Assert.IsTrue(tut.IsActive);

            Object.DestroyImmediate(go);
        }
    }
}