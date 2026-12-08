using System;
using UnityEngine;

namespace PineRidge.Employees
{
    /// <summary>
    /// Mutable runtime/save record for a hired employee (M4).
    /// Pure data + math so it is EditMode-testable without a scene.
    /// </summary>
    [Serializable]
    public class EmployeeInstance
    {
        public string employeeId;
        public string displayName;
        public EmployeeRole role = EmployeeRole.LotAttendant;
        public int dailyWage = 140;

        [Range(0f, 1f)] public float morale = 0.7f;
        [Range(0f, 1f)] public float fatigue = 0f;
        public int xp;
        public int level = 1;

        public string currentTaskStockNumber = "";
        public Core.EmployeeTaskType currentTask = Core.EmployeeTaskType.WashVehicle;
        public float taskProgress; // 0-1
        public bool assigned;

        public int XpForNextLevel => 100 * level;

        public void AddXp(int amount)
        {
            if (amount <= 0) return;
            float levelBonus = (level - 1) * 0.1f;
            float fatiguePenalty = fatigue * 0.2f;
            int gained = Mathf.Max(1, Mathf.RoundToInt(amount * (1f + levelBonus * 0.25f) * (1f - fatiguePenalty)));
            xp += gained;
            while (xp >= XpForNextLevel)
            {
                xp -= XpForNextLevel;
                level++;
                Core.GameEvents.PublishLevelUnlocked(level);
                Core.GameEvents.PublishNotify(displayName + " reached level " + level + "!");
            }
        }
        /// <summary>
        /// End-of-day morale drift: fair pay and a light workload raise
        /// morale; underpaying and overworking drag it down (plan section 8).
        /// </summary>
        public void ProcessDayEnd(EmployeeRoleDef def, bool paidFairly, int tasksCompletedToday)
        {
            float drift = 0f;
            if (paidFairly) drift += 0.075f; else drift -= 0.15f;
            if (tasksCompletedToday >= 3) drift += 0.05f;
            if (tasksCompletedToday == 0) drift -= 0.02f;
            drift -= fatigue * 0.05f;
            morale = Mathf.Clamp01(morale + drift);
            fatigue = Mathf.Clamp01(fatigue - 0.25f); // overnight recovery
        }

        /// <summary>Task quality roll: level, role stats, morale and fatigue all matter.</summary>
        public float TaskQuality(EmployeeRoleDef def)
        {
            float statBase = def != null ? (def.speed + def.care + def.knowledge) / 3f : 0.5f;
            float levelBonus = Mathf.Clamp01((level - 1) * 0.05f);
            return Mathf.Clamp01(statBase * (0.75f + morale * 0.25f) + levelBonus - fatigue * 0.2f);
        }

        public string Summary()
        {
            return displayName + " (" + role + ") Lv" + level +
                   "  wage $" + dailyWage + "/day" +
                   "  morale " + Mathf.RoundToInt(morale * 100f) + "%" +
                   "  fatigue " + Mathf.RoundToInt(fatigue * 100f) + "%";
        }
    }
}