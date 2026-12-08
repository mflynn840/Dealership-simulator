using UnityEngine;

namespace PineRidge.Employees
{
    public enum EmployeeRole
    {
        LotAttendant,
        Detailer,
        SalesAssociate,
        Technician,
        FinanceManager,
        BuyerAppraiser,
        MarketingCoordinator,
        DeliverySpecialist,
        GeneralManager
    }

    /// <summary>
    /// ScriptableObject definition of an employee role (M4, plan section 8).
    /// Drives wage, task affinity and the stats used by task quality rolls.
    /// </summary>
    [CreateAssetMenu(fileName = "EmployeeRoleDef", menuName = "Pine Ridge/Employee Role")]
    public class EmployeeRoleDef : ScriptableObject
    {
        public string id;
        public EmployeeRole role;
        public string displayName;
        [TextArea] public string description;

        [Header("Economy")]
        public int dailyWage = 140;
        [Tooltip("Relative weight when generating job-board candidates.")]
        public int hireWeight = 10;

        [Header("Key stats (0-1, used for task quality)")]
        [Range(0f, 1f)] public float speed = 0.5f;
        [Range(0f, 1f)] public float care = 0.5f;
        [Range(0f, 1f)] public float knowledge = 0.5f;
        [Range(0f, 1f)] public float leadership = 0.5f;

        [Header("Task affinity")]
        public Core.EmployeeTaskType[] preferredTasks = new Core.EmployeeTaskType[0];
    }
}