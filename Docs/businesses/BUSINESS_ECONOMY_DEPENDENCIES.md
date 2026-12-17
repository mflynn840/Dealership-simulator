---
noteId: "27cac7f0fa4e11f19106c51aaa70b593"
tags: []

---

# Business economy dependencies

These dependencies follow the [economy design](../plan/ECONOMY_DESIGN.md), [production and logistics design](../plan/PRODUCTION_LOGISTICS.md) and [business catalog](../plan/BUSINESS_CATALOG.md). They describe the planned operating contracts. See the [implementation tracker](BUSINESS_MASTER_IMPLEMENTATION_TRACKER.md) for current implementation evidence.

| Supply or service path | Shared transaction | Business operation |
| --- | --- | --- |
| Farm → processor or distributor → grocery, restaurant and households | Reserve wholesaler stock and buyer funds, deliver lots, settle accepted quantities. | Harvest and grade produce, receive perishable stock, fulfill baskets or consume ingredients in recipes. |
| Factory → warehouse → retailer, contractor or customer | Consume reserved input lots, create defined outputs, move custody against a shipment manifest. | Operate stations, pick stock to an order, stock shelves or consume materials on site. |
| Materials supplier → contractor → developer, brokerage and landlord | Reserve project materials and funded milestones, authorize parcel work, settle accepted stages, transfer deed or lease rights. | Build and inspect property, show and close a listing, maintain rental units and honor tenancy. |
| Vehicle or parts supplier → dealership and repair shop → owner | Reserve a specific unit or compatible parts, settle the order, transfer vehicle title or charge the completed service. | Receive and inspect vehicles, conduct test drives, operate bays and hand over completed work. |
| Fuel distributor → station → driver | Track bulk delivery, allocate pump stock, post actual dispensed quantity and settle against escrow. | Receive tanker deliveries, authorize a pump session and handle early stop. |
| Utility, equipment and supply providers → operating sites | Pay for capacity and supplies, reserve station use and apply eligible operating time. | Run laundry cycles, arcade sessions, refrigeration, production machines and fictional clinic services. |
| Employers → workers and households | Settle funded payroll for verified work under employment records and task leases. | Perform shifts, staff queues, complete work orders and participate in household demand. |
| Banks, regional suppliers and public counterparties → county firms | Use funded accounts, finite stock or capacity, explicit import/export events and scoped permissions. | Arrange financing where supported, cover local shortages, procure public services and complete freight. |

A single order or job keeps its identity from reservation through delivery and settlement across physical and aggregate simulation. Retrying a command returns its original receipt. An exception such as rejected goods, a partial delivery or a canceled job runs through the shared release, refund or reconciliation rules.


## Implemented supply exchange

- **NPC firm B2B exchanges**: Converted NPC firms publish batch offers for their catalog inputs, paying from funded company wallets upon delivery while decrementing player catalog stock once (no duplicate minting).
- **Domain supply & settlement chains**: `CountyDomains` and `CountyConstructionSubsystem` enforce funded escrow and stock reconciliation for Gas Station bulk fuel (`FuelTankStockMl` -> `FuelPump` -> `CountyVehicleInterfaces::RefuelLiters` + escrow refund), Repair Shop parts & dealership warranties (`RepairLift` -> `CountyVehicleInterfaces::RepairCondition`), Contractor BOM (`Concrete`, `Lumber`, `Fasteners`, `Glass`, `Cladding`) & inspection milestones, Landlord/Real Estate deposits, rent, deed transfers & single commissions, Clinic supply kits (`ClinicExamBed`), Warehouse freight bins/manifests (`WarehouseRack`), and `BankLoan` origination/repayment.
- **Company wallets & permissions**: Businesses maintain `CompanyWalletCents` alongside `CompanyRole` (`Employee`, `Manager`, `Owner`), limiting company wallet withdrawals to `Owner` while preserving funded payroll settlement.
