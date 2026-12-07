using System;
namespace PineRidge.Core
{
    public static class GameEvents
    {
        public static event Action<string> Notify;
        public static event Action<int> CashChanged;
        public static event Action<int> ReputationChanged;
        public static event Action<Vehicles.VehicleInstance> VehicleDelivered;
        public static event Action<Vehicles.VehicleInstance> VehicleSold;
        public static event Action<Customers.CustomerInstance> CustomerArrived;
        public static event Action DayEnded;
        public static event Action<int> LevelUnlocked;
        public static void PublishNotify(string m) => Notify?.Invoke(m);
        public static void PublishCash(int c) => CashChanged?.Invoke(c);
        public static void PublishReputation(int r) => ReputationChanged?.Invoke(r);
        public static void PublishVehicleDelivered(Vehicles.VehicleInstance v) => VehicleDelivered?.Invoke(v);
        public static void PublishVehicleSold(Vehicles.VehicleInstance v) => VehicleSold?.Invoke(v);
        public static void PublishCustomerArrived(Customers.CustomerInstance c) => CustomerArrived?.Invoke(c);
        public static void PublishDayEnded() => DayEnded?.Invoke();
        public static void PublishLevelUnlocked(int l) => LevelUnlocked?.Invoke(l);
    }
}
