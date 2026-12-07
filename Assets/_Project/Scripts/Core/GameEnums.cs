namespace PineRidge.Core
{
    public enum VehicleSaleStatus
    {
        Ordered, InTransit, DeliveredAwaitingInspection, InReconditioning,
        ReadyForSale, Reserved, InTestDrive, InNegotiation,
        SoldAwaitingPickup, DeliveredToBuyer, Auctioned, Returned, Damaged
    }

    public enum CustomerJourneyState
    {
        Lead, Scheduled, Arrived, Browsing, Greeting, NeedsDiscovery,
        VehicleMatch, Walkaround, AwaitingTestDrive, TestDrive,
        PostDrive, Negotiating, FinanceReview, Contracting, Delivery,
        FollowUp, Completed, Left
    }

    public enum CustomerMood { Excited, Comfortable, Uncertain, Frustrated, Leaving }
    public enum KeyStatus { Available, CheckedOut, Missing, Returned }
    public enum LotSlotState { Available, Occupied, Reserved, Delivery, TestDrive, Service, SoldAwaitingPickup, Blocked }
    public enum DealHealth { Healthy, Ok, AtRisk }
    public enum WeatherState { Clear, Overcast, Rain, Fog }
    public enum DriveMode { OnFoot, Driving, Passenger }

    public enum EmployeeTaskType
    {
        MoveVehicle, WashVehicle, DetailVehicle, RefuelOrCharge,
        InspectVehicle, RepairVehicle, RetrieveKey, ReturnKey,
        GreetCustomer, AssistWalkaround, FollowUpLead,
        PrepareDelivery, RunCampaign, RestockLobby, CleanLobby
    }
}
