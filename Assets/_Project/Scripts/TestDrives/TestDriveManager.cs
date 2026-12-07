using UnityEngine;
using PineRidge.Core;
using PineRidge.Vehicles;
using PineRidge.Customers;

namespace PineRidge.TestDrives
{
    public class TestDriveManager : MonoBehaviour
    {
        private VehicleInstance currentVehicle;
        private CustomerInstance currentCustomer;
        private float driveStartTime;

        public bool IsTestDriveActive { get; private set; }
        public VehicleInstance CurrentVehicle => currentVehicle;

        public void StartTestDrive(VehicleInstance vehicle, CustomerInstance customer)
        {
            if (vehicle == null || customer == null) return;
            currentVehicle = vehicle;
            currentCustomer = customer;
            vehicle.status = VehicleSaleStatus.InTestDrive;
            customer.state = CustomerJourneyState.TestDrive;
            IsTestDriveActive = true;
            driveStartTime = Time.time;
            GameEvents.PublishNotify("Test drive started for " + customer.displayName);
        }

        public void EndTestDrive()
        {
            if (!IsTestDriveActive) return;
            IsTestDriveActive = false;
            if (currentVehicle != null)
                currentVehicle.status = VehicleSaleStatus.ReadyForSale;
            if (currentCustomer != null)
                currentCustomer.state = CustomerJourneyState.PostDrive;
            float driveSeconds = Time.time - driveStartTime;
            GameEvents.PublishNotify("Test drive finished after " + Mathf.RoundToInt(driveSeconds) + " seconds");
            currentVehicle = null;
            currentCustomer = null;
        }

        public float GetDriveProgress()
        {
            if (!IsTestDriveActive) return 0f;
            return Mathf.Clamp01((Time.time - driveStartTime) / 90f);
        }
    }
}