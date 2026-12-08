using System.Collections.Generic;
using UnityEngine;
using PineRidge.Core;

namespace PineRidge.Employees
{
    /// <summary>
    /// M4 employee service: hiring from a job board, payroll, task
    /// assignment/progress, XP/levels and morale. Pure logic lives in
    /// EmployeeInstance; this MonoBehaviour owns the roster and the
    /// day-end payroll tick.
    /// </summary>
    public class EmployeeService : MonoBehaviour
    {
        public static EmployeeService Instance { get; private set; }

        private readonly List<EmployeeInstance> employees = new List<EmployeeInstance>();
        public IReadOnlyList<EmployeeInstance> Employees => employees;

        private int tasksCompletedToday;

        [Tooltip("Role definitions used for hiring and quality rolls; falls back to built-in defaults when empty.")]
        [SerializeField] private EmployeeRoleDef[] roleDefs = new EmployeeRoleDef[0];

        [Tooltip("Wage multiplier above which pay counts as fair (morale bonus).")]
        [Range(1f, 2f)] public float fairPayMultiplier = 1f;

        private void Awake()
        {
            if (Instance != null) { Destroy(gameObject); return; }
            Instance = this;
            DontDestroyOnLoad(gameObject);
            GameEvents.DayEnded += OnDayEnded;
        }

        private void OnDestroy()
        {
            GameEvents.DayEnded -= OnDayEnded;
            if (Instance == this) Instance = null;
        }

        private void Update()
        {
            TickTasks(Time.deltaTime);
        }

        public EmployeeRoleDef GetRoleDef(EmployeeRole role)
        {
            foreach (var def in roleDefs)
                if (def != null && def.role == role) return def;
            return DefaultRoleDefs.Find(d => d.role == role);
        }

        public IReadOnlyList<EmployeeRoleDef> AvailableRoles =>
            roleDefs.Length > 0 ? roleDefs : DefaultRoleDefs;

        public EmployeeInstance Hire(EmployeeRoleDef def, string name)
        {
            if (def == null) return null;
            var e = new EmployeeInstance
            {
                employeeId = "EMP-" + (employees.Count + 1).ToString("D3"),
                displayName = string.IsNullOrEmpty(name) ? def.displayName : name,
                role = def.role,
                dailyWage = def.dailyWage
            };
            employees.Add(e);
            GameEvents.PublishNotify("Hired " + e.displayName + " (" + def.displayName + ") at $" + e.dailyWage + "/day");
            return e;
        }

        public bool Fire(EmployeeInstance e)
        {
            if (e == null) return false;
            bool removed = employees.Remove(e);
            if (removed) GameEvents.PublishNotify(e.displayName + " left the team");
            return removed;
        }

        public void AssignTask(EmployeeInstance e, EmployeeTaskType task, string stockNumber)
        {
            if (e == null) return;
            e.assigned = true;
            e.currentTask = task;
            e.currentTaskStockNumber = stockNumber ?? "";
            e.taskProgress = 0f;
        }

        public void UnassignTask(EmployeeInstance e)
        {
            if (e == null) return;
            e.assigned = false;
            e.taskProgress = 0f;
            e.currentTaskStockNumber = "";
        }

        /// <summary>Advance all assigned employees' tasks by dt. Returns tasks completed this call.</summary>
        public int TickTasks(float dt)
        {
            int completed = 0;
            foreach (var e in employees)
            {
                if (!e.assigned) continue;
                var def = GetRoleDef(e.role);
                float speed = def != null ? 0.5f + def.speed : 0.75f;
                e.taskProgress += dt * 0.05f * speed * (0.75f + e.morale * 0.25f);
                if (e.taskProgress >= 1f)
                {
                    e.taskProgress = 0f;
                    tasksCompletedToday++;
                    completed++;
                    e.AddXp(20);
                    ApplyTaskEffect(e, def);
                    e.assigned = false;
                    e.currentTaskStockNumber = "";
                }
            }
            return completed;
        }

        /// <summary>Apply a small gameplay effect when a task completes.</summary>
        private void ApplyTaskEffect(EmployeeInstance e, EmployeeRoleDef def)
        {
            float quality = e.TaskQuality(def);
            var inv = Inventory.InventoryService.Instance;
            Vehicles.VehicleInstance target = null;
            if (inv != null)
            {
                foreach (var v in inv.Vehicles)
                    if (v.stockNumber == e.currentTaskStockNumber) { target = v; break; }
            }
            switch (e.currentTask)
            {
                case EmployeeTaskType.WashVehicle:
                case EmployeeTaskType.DetailVehicle:
                    if (target != null)
                        target.condition = Mathf.Clamp01(target.condition + 0.05f + quality * 0.1f);
                    break;
                case EmployeeTaskType.RefuelOrCharge:
                    if (target != null)
                        target.fuel = Mathf.Clamp01(target.fuel + 0.3f + quality * 0.2f);
                    break;
                case EmployeeTaskType.GreetCustomer:
                    if (GameManager.Instance != null) GameManager.Instance.ChangeReputation(1);
                    break;
                case EmployeeTaskType.RunCampaign:
                    if (GameManager.Instance != null) GameManager.Instance.ChangeReputation(1);
                    break;
            }
            GameEvents.PublishNotify(e.displayName + " finished " + e.currentTask + " (quality " + Mathf.RoundToInt(quality * 100f) + "%)");
        }

        private void OnDayEnded()
        {
            int payroll = 0;
            foreach (var e in employees) payroll += e.dailyWage;

            int cash = GameManager.Instance != null ? GameManager.Instance.CurrentCash : 0;
            bool paidFairly = payroll > 0 ? cash >= payroll * fairPayMultiplier : true;

            if (payroll > 0 && GameManager.Instance != null)
            {
                GameManager.Instance.AddCash(-payroll);
                GameEvents.PublishNotify("Payroll: -$" + payroll.ToString("N0") + (paidFairly ? " (paid fairly)" : " (tight!)"));
            }

            foreach (var e in employees)
            {
                e.ProcessDayEnd(GetRoleDef(e.role), paidFairly, tasksCompletedToday);
            }
            tasksCompletedToday = 0;
        }

        public int DailyPayroll
        {
            get
            {
                int total = 0;
                foreach (var e in employees) total += e.dailyWage;
                return total;
            }
        }

        /// <summary>Built-in role definitions used when no ScriptableObjects are assigned.</summary>
        public static readonly List<EmployeeRoleDef> DefaultRoleDefs = new List<EmployeeRoleDef>
        {
            new EmployeeRoleDef { id = "lot_attendant", role = EmployeeRole.LotAttendant, displayName = "Lot Attendant", dailyWage = 120, speed = 0.7f, care = 0.5f, knowledge = 0.3f },
            new EmployeeRoleDef { id = "detailer", role = EmployeeRole.Detailer, displayName = "Detailer", dailyWage = 130, speed = 0.5f, care = 0.8f, knowledge = 0.4f },
            new EmployeeRoleDef { id = "sales_associate", role = EmployeeRole.SalesAssociate, displayName = "Sales Associate", dailyWage = 150, speed = 0.5f, care = 0.6f, knowledge = 0.7f },
            new EmployeeRoleDef { id = "technician", role = EmployeeRole.Technician, displayName = "Technician", dailyWage = 170, speed = 0.5f, care = 0.7f, knowledge = 0.8f },
            new EmployeeRoleDef { id = "finance_manager", role = EmployeeRole.FinanceManager, displayName = "Finance Manager", dailyWage = 180, speed = 0.6f, care = 0.6f, knowledge = 0.8f },
            new EmployeeRoleDef { id = "buyer_appraiser", role = EmployeeRole.BuyerAppraiser, displayName = "Buyer / Appraiser", dailyWage = 175, speed = 0.5f, care = 0.6f, knowledge = 0.9f },
            new EmployeeRoleDef { id = "marketing_coordinator", role = EmployeeRole.MarketingCoordinator, displayName = "Marketing Coordinator", dailyWage = 160, speed = 0.7f, care = 0.5f, knowledge = 0.7f },
            new EmployeeRoleDef { id = "delivery_specialist", role = EmployeeRole.DeliverySpecialist, displayName = "Delivery Specialist", dailyWage = 140, speed = 0.6f, care = 0.8f, knowledge = 0.5f },
            new EmployeeRoleDef { id = "general_manager", role = EmployeeRole.GeneralManager, displayName = "General Manager", dailyWage = 220, speed = 0.6f, care = 0.7f, knowledge = 0.8f, leadership = 0.9f },
        };
    }
}