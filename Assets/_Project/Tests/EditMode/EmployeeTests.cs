using NUnit.Framework;
using PineRidge.Core;
using PineRidge.Employees;

namespace PineRidge.Tests.EditMode
{
    public class EmployeeTests
    {
        private EmployeeRoleDef MakeDef()
        {
            return new EmployeeRoleDef
            {
                id = "detailer",
                role = EmployeeRole.Detailer,
                displayName = "Detailer",
                dailyWage = 130,
                speed = 0.6f,
                care = 0.8f,
                knowledge = 0.5f
            };
        }

        private EmployeeInstance MakeEmployee()
        {
            return new EmployeeInstance
            {
                employeeId = "EMP-001",
                displayName = "Test Employee",
                role = EmployeeRole.Detailer,
                dailyWage = 130,
                morale = 0.7f,
                fatigue = 0f
            };
        }

        [Test]
        public void AddXp_LevelsUp_AtThreshold()
        {
            var e = MakeEmployee();
            e.AddXp(100);
            Assert.AreEqual(2, e.level);
            Assert.AreEqual(0, e.xp);
        }

        [Test]
        public void AddXp_MultipleLevels()
        {
            var e = MakeEmployee();
            e.AddXp(350);
            Assert.AreEqual(3, e.level);
            Assert.AreEqual(50, e.xp);
        }

        [Test]
        public void AddXp_NonPositive_IsIgnored()
        {
            var e = MakeEmployee();
            e.AddXp(0);
            Assert.AreEqual(0, e.xp);
            Assert.AreEqual(1, e.level);
        }

        [Test]
        public void ProcessDayEnd_FairPay_RaisesMorale()
        {
            var e = MakeEmployee();
            float before = e.morale;
            e.ProcessDayEnd(MakeDef(), paidFairly: true, tasksCompletedToday: 2);
            Assert.Greater(e.morale, before);
        }

        [Test]
        public void ProcessDayEnd_Underpaid_LowersMorale()
        {
            var e = MakeEmployee();
            e.morale = 0.5f;
            e.ProcessDayEnd(MakeDef(), paidFairly: false, tasksCompletedToday: 2);
            Assert.Less(e.morale, 0.5f);
        }

        [Test]
        public void ProcessDayEnd_RecoversFatigue()
        {
            var e = MakeEmployee();
            e.fatigue = 0.8f;
            e.ProcessDayEnd(MakeDef(), paidFairly: true, tasksCompletedToday: 1);
            Assert.Less(e.fatigue, 0.8f);
        }

        [Test]
        public void TaskQuality_WithinUnitRange()
        {
            var e = MakeEmployee();
            float q = e.TaskQuality(MakeDef());
            Assert.GreaterOrEqual(q, 0f);
            Assert.LessOrEqual(q, 1f);
        }

        [Test]
        public void TaskQuality_HighMoraleBeatsLowMorale()
        {
            var def = MakeDef();
            var happy = MakeEmployee();
            happy.morale = 0.9f;
            var sad = MakeEmployee();
            sad.morale = 0.2f;
            Assert.Greater(happy.TaskQuality(def), sad.TaskQuality(def));
        }

        [Test]
        public void TaskQuality_FatigueReducesQuality()
        {
            var def = MakeDef();
            var fresh = MakeEmployee();
            var tired = MakeEmployee();
            tired.fatigue = 0.9f;
            Assert.Greater(fresh.TaskQuality(def), tired.TaskQuality(def));
        }

        [Test]
        public void DefaultRoleDefs_ContainsNineRoles()
        {
            Assert.AreEqual(9, EmployeeService.DefaultRoleDefs.Count);
        }

        [Test]
        public void DefaultRoleDefs_AllHaveWages()
        {
            foreach (var def in EmployeeService.DefaultRoleDefs)
                Assert.Greater(def.dailyWage, 0, def.id + " should have a daily wage");
        }
    }
}