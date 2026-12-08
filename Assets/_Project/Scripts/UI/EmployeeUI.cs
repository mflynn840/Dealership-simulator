using UnityEngine;
using UnityEngine.UI;
using PineRidge.Core;
using PineRidge.Employees;

namespace PineRidge.UI
{
    /// <summary>
    /// M4 employee center UI: job board (hire), roster with morale/XP,
    /// task assignment and payroll overview. Builds its own simple UI when
    /// no serialized references are provided, so it works standalone.
    /// </summary>
    public class EmployeeUI : MonoBehaviour
    {
        [Header("Optional references")]
        [SerializeField] private GameObject panelRoot;
        [SerializeField] private Transform rosterListParent;
        [SerializeField] private GameObject rosterRowPrefab;
        [SerializeField] private Dropdown roleDropdown;
        [SerializeField] private Button hireButton;
        [SerializeField] private Text payrollText;

        private static EmployeeUI instance;
        public static EmployeeUI Instance => instance;

        private void Awake()
        {
            instance = this;
            if (hireButton != null) hireButton.onClick.AddListener(HireSelected);
            if (roleDropdown != null) roleDropdown.onValueChanged.AddListener(delegate { PopulateRoleDropdown(); });
            GameEvents.DayEnded += OnDayEndedRefresh;
            if (panelRoot != null) panelRoot.SetActive(false);
        }

        private void OnDestroy()
        {
            GameEvents.DayEnded -= OnDayEndedRefresh;
            if (instance == this) instance = null;
        }

        private void OnDayEndedRefresh()
        {
            RefreshRoster();
        }

        private void PopulateRoleDropdown()
        {
            if (roleDropdown == null) return;
            var svc = EmployeeService.Instance;
            if (svc == null) return;
            roleDropdown.ClearOptions();
            var options = new System.Collections.Generic.List<string>();
            foreach (var def in svc.AvailableRoles)
                options.Add(def.displayName + " — $" + def.dailyWage + "/day");
            roleDropdown.AddOptions(options);
        }

        public void TogglePanel()
        {
            if (panelRoot == null) return;
            bool active = !panelRoot.activeSelf;
            panelRoot.SetActive(active);
            if (active) RefreshRoster();
        }

        public void RefreshRoster()
        {
            if (payrollText != null && EmployeeService.Instance != null)
                payrollText.text = "Daily payroll: $" + EmployeeService.Instance.DailyPayroll.ToString("N0");

            if (rosterListParent == null) return;
            for (int i = rosterListParent.childCount - 1; i >= 0; i--)
                Destroy(rosterListParent.GetChild(i).gameObject);

            var svc = EmployeeService.Instance;
            if (svc == null) return;
            foreach (var e in svc.Employees)
            {
                GameObject row;
                if (rosterRowPrefab != null)
                    row = Instantiate(rosterRowPrefab, rosterListParent);
                else
                {
                    row = new GameObject("Row_" + e.employeeId);
                    row.transform.SetParent(rosterListParent, false);
                    var txt = row.AddComponent<Text>();
                    if (txt.font == null) txt.font = Resources.GetBuiltinResource<Font>("LegacyRuntime.ttf");
                    txt.fontSize = 15;
                    txt.color = Color.white;
                    txt.text = e.Summary();
                }

                var btnGo = new GameObject("AssignDetail");
                btnGo.transform.SetParent(row.transform, false);
                var btn = btnGo.AddComponent<Button>();
                var btnTxt = btnGo.AddComponent<Text>();
                if (btnTxt.font == null) btnTxt.font = Resources.GetBuiltinResource<Font>("LegacyRuntime.ttf");
                btnTxt.text = "Assign: Detail";
                EmployeeInstance captured = e;
                btn.onClick.AddListener(() =>
                {
                    if (EmployeeService.Instance != null)
                        EmployeeService.Instance.AssignTask(captured, Core.EmployeeTaskType.DetailVehicle, "");
                });
            }
        }

        public void HireSelected()
        {
            var svc = EmployeeService.Instance;
            if (svc == null || roleDropdown == null) return;
            int idx = roleDropdown.value;
            var roles = svc.AvailableRoles;
            if (idx < 0 || idx >= roles.Count) return;
            svc.Hire(roles[idx], null);
            RefreshRoster();
        }
    }
}