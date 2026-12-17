// All 27 authored Enterprise County campaigns (81 chapters) from Docs/quests/QUEST_IMPLEMENTATION_TRACKER.md.
// Each chapter binds to an authoritative domain gate (business loop, service ticket, agency case, loan, or scenario).

enum class ECountyCampaignDomain : uint8
{
	BusinessCycle,
	FuelStation,
	Landlord,
	RealEstate,
	Contractor,
	Clinic,
	RepairShop,
	WarehouseFreight,
	BankLoan,
	AgencyPolice,
	AgencyFBI,
	AgencyIRS,
	ScenarioCrisis,
	ScenarioTheft,
	RestrictedBotanical,
	RestrictedLab,
	CivicPolicy
};

struct FCountyCampaignChapterDef
{
	FName ChapterId;
	FName CampaignId;
	FString CampaignTitle;
	FString ChapterTitle;
	FString ContactName;
	FString Location;
	FString Objective;
	FString ChoiceA;
	FString ChoiceB;
	FString ConsequenceSummary;
	ECountyCampaignDomain Domain = ECountyCampaignDomain::BusinessCycle;
	ECountyBusinessType BusinessType = ECountyBusinessType::RetailStore;
	int32 RequiredLoops = 1;
};

inline const TArray<FCountyCampaignChapterDef>& GetCountyCampaignChapters()
{
	static const TArray<FCountyCampaignChapterDef> Chapters = {
		// 1. Arcade (3)
		{TEXT("arcade-01-quarter-after-quarter"), TEXT("arcade"), TEXT("Pixel Pier Arcade"), TEXT("Quarter After Quarter"), TEXT("Alex Chen"), TEXT("Pixel Pier Arcade"),
			TEXT("Verify machines, post the fee, and complete a paid arcade session."), TEXT("Offer discounted group block"), TEXT("Fund a new cabinet"),
			TEXT("Group block builds recurring visits; new cabinet attracts variety-seekers."), ECountyCampaignDomain::BusinessCycle, ECountyBusinessType::Arcade, 1},
		{TEXT("arcade-02-the-broken-cabinet"), TEXT("arcade"), TEXT("Pixel Pier Arcade"), TEXT("The Broken Cabinet"), TEXT("Alex Chen"), TEXT("Pixel Pier Game Floor"),
			TEXT("Record the interruption and log a parts-backed repair ticket."), TEXT("Refund unused session time"), TEXT("Issue confirmed future booking"),
			TEXT("Refund closes the dispute immediately; booking preserves goodwill."), ECountyCampaignDomain::RepairShop, ECountyBusinessType::Arcade, 1},
		{TEXT("arcade-03-a-new-kind-of-high-score"), TEXT("arcade"), TEXT("Pixel Pier Arcade"), TEXT("A New Kind of High Score"), TEXT("Alex Chen"), TEXT("Pixel Pier Tournament Stage"),
			TEXT("Record a tournament score on an arcade cabinet with no cash prize."), TEXT("Run community bracket"), TEXT("Host cooperative team challenge"),
			TEXT("Brackets drive rivalry; co-op increases group bookings."), ECountyCampaignDomain::BusinessCycle, ECountyBusinessType::Arcade, 2},

		// 2. Bank (3)
		{TEXT("bank-01-the-first-loan-review"), TEXT("bank"), TEXT("County Community Bank"), TEXT("The First Loan Review"), TEXT("Avery Shah"), TEXT("County Community Bank"),
			TEXT("Originate a funded loan with clear rate and repayment terms."), TEXT("Approve smaller conservative loan"), TEXT("Require co-funded deposit"),
			TEXT("Smaller loan reduces exposure; deposit protects reserves."), ECountyCampaignDomain::BankLoan, ECountyBusinessType::CarDealership, 1},
		{TEXT("bank-02-a-payment-missed"), TEXT("bank"), TEXT("County Community Bank"), TEXT("A Payment Missed"), TEXT("Avery Shah"), TEXT("Bank Service Desk"),
			TEXT("Make a verified loan repayment or hardship adjustment."), TEXT("Extend one payment date"), TEXT("Restructure three payments"),
			TEXT("Extension eases short-term cash; restructuring lowers each installment."), ECountyCampaignDomain::BankLoan, ECountyBusinessType::CarDealership, 1},
		{TEXT("bank-03-a-bank-that-stays-open"), TEXT("bank"), TEXT("County Community Bank"), TEXT("A Bank That Stays Open"), TEXT("Avery Shah"), TEXT("Bank Board Room"),
			TEXT("Close active loan reconciliation and confirm bank reserve standing."), TEXT("Open small-business service desk"), TEXT("Fund emergency lending reserve"),
			TEXT("Service desk improves access; reserve sustains downturn lending."), ECountyCampaignDomain::BankLoan, ECountyBusinessType::CarDealership, 1},

		// 3. Botanical Co-op (3)
		{TEXT("botanical_coop-01-the-cooperative-charter"), TEXT("botanical_coop"), TEXT("Juniper House Co-op"), TEXT("The Cooperative Charter"), TEXT("Beck Rowan"), TEXT("Juniper House Co-op"),
			TEXT("Run licensed planter production with visible inventory."), TEXT("Equal vote per grower"), TEXT("Weighted vote by ownership share"),
			TEXT("Equal voting widens input; weighted voting reflects capital."), ECountyCampaignDomain::RestrictedBotanical, ECountyBusinessType::BotanicalCoop, 1},
		{TEXT("botanical_coop-02-the-label-dispute"), TEXT("botanical_coop"), TEXT("Juniper House Co-op"), TEXT("The Label Dispute"), TEXT("Beck Rowan"), TEXT("Juniper House Packing Room"),
			TEXT("Reconcile batch records and complete curing."), TEXT("Hold for member review"), TEXT("Ship verified neutral description"),
			TEXT("Review protects confidence; neutral label meets delivery schedule."), ECountyCampaignDomain::RestrictedBotanical, ECountyBusinessType::BotanicalCoop, 2},
		{TEXT("botanical_coop-03-the-member-vote"), TEXT("botanical_coop"), TEXT("Juniper House Co-op"), TEXT("The Member Vote"), TEXT("Beck Rowan"), TEXT("Juniper House Meeting Room"),
			TEXT("Fulfill licensed co-op contracts and record the member vote."), TEXT("Accept smaller guaranteed order"), TEXT("Reserve capacity for local buyers"),
			TEXT("Guaranteed order stabilizes staff; local buyers diversify demand."), ECountyCampaignDomain::RestrictedBotanical, ECountyBusinessType::BotanicalCoop, 3},

		// 4. Contractor (3)
		{TEXT("contractor-01-the-bid-on-paper"), TEXT("contractor"), TEXT("Blueprint for Us"), TEXT("The Bid on Paper"), TEXT("Inez Morales"), TEXT("Learning Annex Parcel"),
			TEXT("Submit and accept a funded contractor milestone bid."), TEXT("Quote premium finish"), TEXT("Standard finish + accessibility ramp"),
			TEXT("Premium earns design praise; standard finish improves accessibility."), ECountyCampaignDomain::Contractor, ECountyBusinessType::ContractorBuilder, 1},
		{TEXT("contractor-02-the-change-order"), TEXT("contractor"), TEXT("Blueprint for Us"), TEXT("The Change Order"), TEXT("Inez Morales"), TEXT("Learning Annex Worksite"),
			TEXT("Deliver site materials and pass code inspection."), TEXT("Rescope decorative trim to hold date"), TEXT("Request formal schedule extension"),
			TEXT("Rescoping opens on time; extension preserves original finish."), ECountyCampaignDomain::Contractor, ECountyBusinessType::ContractorBuilder, 1},
		{TEXT("contractor-03-the-open-door"), TEXT("contractor"), TEXT("Blueprint for Us"), TEXT("The Open Door"), TEXT("Inez Morales"), TEXT("Learning Annex Entrance"),
			TEXT("Settle inspected contractor milestone."), TEXT("Hold opening briefly for touch-up"), TEXT("Open with documented holdback"),
			TEXT("Touch-up closes all items; holdback opens doors earlier."), ECountyCampaignDomain::Contractor, ECountyBusinessType::ContractorBuilder, 1},

		// 5. Court (3)
		{TEXT("court-01-the-tenant-s-appeal"), TEXT("court"), TEXT("County Courthouse"), TEXT("The Tenant's Appeal"), TEXT("Judge Helena Ward"), TEXT("County Courthouse Hearing Room"),
			TEXT("Verify lease/property records and file a fair hearing."), TEXT("Request missing record first"), TEXT("Proceed with uncertainty disclosed"),
			TEXT("Request clarifies timeline; proceeding avoids delay."), ECountyCampaignDomain::AgencyPolice, ECountyBusinessType::Landlord, 1},
		{TEXT("court-02-the-fine-reversed"), TEXT("court"), TEXT("County Courthouse"), TEXT("The Fine Reversed"), TEXT("Judge Helena Ward"), TEXT("Courthouse Records Desk"),
			TEXT("Review agency notice and issue independent finding."), TEXT("Dismiss mismatched notice"), TEXT("Return for corrected filing"),
			TEXT("Dismissal closes matter; return restarts response window."), ECountyCampaignDomain::AgencyPolice, ECountyBusinessType::Landlord, 1},
		{TEXT("court-03-the-record-sealed"), TEXT("court"), TEXT("County Courthouse"), TEXT("The Record Sealed"), TEXT("Judge Helena Ward"), TEXT("Courthouse Hearing Room"),
			TEXT("Finalize independent review and close court record."), TEXT("Seal for appeal window"), TEXT("Return restricted record to source"),
			TEXT("Sealing preserves appeal access; return minimizes retention."), ECountyCampaignDomain::AgencyPolice, ECountyBusinessType::Landlord, 1},

		// 6. Crisis Response (3)
		{TEXT("crisis_response-01-the-notice"), TEXT("crisis_response"), TEXT("County Emergency Desk"), TEXT("The Notice"), TEXT("Cora Vale"), TEXT("County Emergency Desk"),
			TEXT("Opt in to responder dispatch and confirm reception staffing."), TEXT("Open large civic center reception"), TEXT("Open smaller library reception"),
			TEXT("Civic center holds more; library opens faster."), ECountyCampaignDomain::ScenarioCrisis, ECountyBusinessType::DoctorsOffice, 1},
		{TEXT("crisis_response-02-a-name-on-the-list"), TEXT("crisis_response"), TEXT("County Emergency Desk"), TEXT("A Name on the List"), TEXT("Cora Vale"), TEXT("County Emergency Reception"),
			TEXT("Complete consented responder check-in task."), TEXT("Use private callback roster"), TEXT("Post general service schedule"),
			TEXT("Callbacks protect privacy; public board speeds updates."), ECountyCampaignDomain::ScenarioCrisis, ECountyBusinessType::DoctorsOffice, 1},
		{TEXT("crisis_response-03-the-all-clear"), TEXT("crisis_response"), TEXT("County Emergency Desk"), TEXT("The All-Clear"), TEXT("Cora Vale"), TEXT("County Recovery Office"),
			TEXT("Close responder log and restore town service."), TEXT("Publish early status update"), TEXT("Wait for full formal briefing"),
			TEXT("Early update calms rumor; formal briefing is comprehensive."), ECountyCampaignDomain::ScenarioCrisis, ECountyBusinessType::DoctorsOffice, 1},

		// 7. Doctor's Office (3)
		{TEXT("doctors_office-01-the-first-appointment"), TEXT("doctors_office"), TEXT("Cedar Clinic"), TEXT("The First Appointment"), TEXT("Dr. Emi Sato"), TEXT("Cedar Clinic Reception"),
			TEXT("Verify consent, medical supplies, and complete a clinic visit."), TEXT("Honor scheduled booking first"), TEXT("Reserve one station for walk-ins"),
			TEXT("Booking avoids cancellations; walk-in slot widens access."), ECountyCampaignDomain::Clinic, ECountyBusinessType::DoctorsOffice, 1},
		{TEXT("doctors_office-02-a-bill-in-plain-language"), TEXT("doctors_office"), TEXT("Cedar Clinic"), TEXT("A Bill in Plain Language"), TEXT("Dr. Emi Sato"), TEXT("Cedar Clinic Billing Desk"),
			TEXT("Reconcile clinic billing or county coverage."), TEXT("Pause billing pending payer"), TEXT("Settle undisputed portion now"),
			TEXT("Pause prevents billing error; partial keeps clinic solvent."), ECountyCampaignDomain::Clinic, ECountyBusinessType::DoctorsOffice, 2},
		{TEXT("doctors_office-03-a-clinic-that-can-stay-open"), TEXT("doctors_office"), TEXT("Cedar Clinic"), TEXT("A Clinic That Can Stay Open"), TEXT("Dr. Emi Sato"), TEXT("Cedar Clinic Courtyard"),
			TEXT("Publish clinic capacity and sustain clinic operations."), TEXT("Accept county public contract"), TEXT("Fund private hardship reserve"),
			TEXT("Public contract stabilizes volume; reserve preserves autonomy."), ECountyCampaignDomain::Clinic, ECountyBusinessType::DoctorsOffice, 3},

		// 8. Factory (3)
		{TEXT("factory-01-a-line-with-limits"), TEXT("factory"), TEXT("County Packaging Works"), TEXT("A Line With Limits"), TEXT("June Foster"), TEXT("County Packaging Works"),
			TEXT("Receive timber inputs and run a manufacturing production cycle."), TEXT("Accept smaller immediate order"), TEXT("Negotiate staged delivery"),
			TEXT("Small order ships faster; staged delivery secures full contract."), ECountyCampaignDomain::BusinessCycle, ECountyBusinessType::Factory, 1},
		{TEXT("factory-02-the-quiet-alarm"), TEXT("factory"), TEXT("County Packaging Works"), TEXT("The Quiet Alarm"), TEXT("June Foster"), TEXT("Packaging Works Floor"),
			TEXT("Verify utility panel & complete second batch safely."), TEXT("Approve cleared overtime"), TEXT("Renegotiate delivery window"),
			TEXT("Overtime recovers schedule; renegotiation protects margins."), ECountyCampaignDomain::BusinessCycle, ECountyBusinessType::Factory, 2},
		{TEXT("factory-03-the-delivered-count"), TEXT("factory"), TEXT("County Packaging Works"), TEXT("The Delivered Count"), TEXT("June Foster"), TEXT("Packaging Works Loading Bay"),
			TEXT("Reconcile finished furniture shipment and expand capacity."), TEXT("Upgrade station throughput"), TEXT("Build operating cash reserve"),
			TEXT("Expansion increases output; reserve improves resilience."), ECountyCampaignDomain::BusinessCycle, ECountyBusinessType::Factory, 3},

		// 9. Farm (3)
		{TEXT("farm-01-the-season-ledger"), TEXT("farm"), TEXT("Red Barn Cooperative"), TEXT("The Season Ledger"), TEXT("Dottie Reed"), TEXT("Red Barn Cooperative"),
			TEXT("Sow food seeds and complete a farm harvest cycle."), TEXT("Prioritize school lunch contract"), TEXT("Split batch among local buyers"),
			TEXT("School contract is steady; splitting builds local goodwill."), ECountyCampaignDomain::BusinessCycle, ECountyBusinessType::Farm, 1},
		{TEXT("farm-02-the-shared-water-window"), TEXT("farm"), TEXT("Red Barn Cooperative"), TEXT("The Shared Water Window"), TEXT("Dottie Reed"), TEXT("Co-op Utility Board"),
			TEXT("Irrigate crops and complete a second harvest cycle."), TEXT("Claim full irrigation slot"), TEXT("Share water slot with neighbor"),
			TEXT("Full slot secures yield; sharing strengthens co-op ties."), ECountyCampaignDomain::BusinessCycle, ECountyBusinessType::Farm, 2},
		{TEXT("farm-03-a-table-at-the-fair"), TEXT("farm"), TEXT("Red Barn Cooperative"), TEXT("A Table at the Fair"), TEXT("Dottie Reed"), TEXT("County Harvest Fair"),
			TEXT("Deliver produce and close the season ledger."), TEXT("Sell batch at Harvest Fair"), TEXT("Fulfill signed local deliveries first"),
			TEXT("Fair brings quick cash; local deliveries cement trust."), ECountyCampaignDomain::BusinessCycle, ECountyBusinessType::Farm, 3},

		// 10. FBI (3)
		{TEXT("fbi-01-the-referral"), TEXT("fbi"), TEXT("Regional Investigation Office"), TEXT("The Referral"), TEXT("Agent Nia Brooks"), TEXT("Regional Investigation Office"),
			TEXT("Accept a formally referred regional investigation case."), TEXT("Review records sequentially"), TEXT("Confirm shared identity key first"),
			TEXT("Sequential review is fast; key check prevents false matches."), ECountyCampaignDomain::AgencyFBI, ECountyBusinessType::CarDealership, 1},
		{TEXT("fbi-02-three-receipts"), TEXT("fbi"), TEXT("Regional Investigation Office"), TEXT("Three Receipts"), TEXT("Agent Nia Brooks"), TEXT("County Records Annex"),
			TEXT("Audit authorized receipts under independent review."), TEXT("Close as clerical mismatch"), TEXT("Request narrow review extension"),
			TEXT("Closing avoids overreach; extension resolves discrepancy."), ECountyCampaignDomain::AgencyFBI, ECountyBusinessType::CarDealership, 1},
		{TEXT("fbi-03-a-shared-finding"), TEXT("fbi"), TEXT("Regional Investigation Office"), TEXT("A Shared Finding"), TEXT("Agent Nia Brooks"), TEXT("Regional Investigation Office"),
			TEXT("Submit final sourced finding to independent reviewer."), TEXT("Publish joint agency correction"), TEXT("Let county issue local update"),
			TEXT("Joint notice aligns agencies; local update keeps county ownership."), ECountyCampaignDomain::AgencyFBI, ECountyBusinessType::CarDealership, 1},

		// 11. Freight (3)
		{TEXT("freight-01-first-route-out"), TEXT("freight"), TEXT("County Freight Yard"), TEXT("First Route Out"), TEXT("Milo Grant"), TEXT("County Freight Yard"),
			TEXT("Receive stock into warehouse and dispatch a freight manifest."), TEXT("Prioritize perishable produce"), TEXT("Prioritize public clinic supplies"),
			TEXT("Selected route arrives first; alternate gets revised ETA."), ECountyCampaignDomain::WarehouseFreight, ECountyBusinessType::Factory, 1},
		{TEXT("freight-02-a-seal-that-does-not-match"), TEXT("freight"), TEXT("County Freight Yard"), TEXT("A Seal That Does Not Match"), TEXT("Milo Grant"), TEXT("Depot Transfer Bay"),
			TEXT("Verify manifest stock counts and dispatch next load."), TEXT("Hold load for full recount"), TEXT("Move to secure hold under exception"),
			TEXT("Recount resolves count now; secure hold preserves custody."), ECountyCampaignDomain::WarehouseFreight, ECountyBusinessType::Factory, 1},
		{TEXT("freight-03-routes-worth-keeping"), TEXT("freight"), TEXT("County Freight Yard"), TEXT("Routes Worth Keeping"), TEXT("Milo Grant"), TEXT("County Freight Yard"),
			TEXT("Reconcile warehouse bins and close freight route."), TEXT("Purchase a second cargo van"), TEXT("Contract spare carrier capacity"),
			TEXT("Second van lowers unit cost; contracting stays flexible."), ECountyCampaignDomain::WarehouseFreight, ECountyBusinessType::Factory, 1},

		// 12. Gas Station (3)
		{TEXT("gas_station-01-the-first-delivery"), TEXT("gas_station"), TEXT("Mile Marker Station"), TEXT("The First Delivery"), TEXT("Owen Price"), TEXT("Mile Marker Station"),
			TEXT("Accept tanker fuel delivery and post pump prices."), TEXT("Reserve essential route buffer"), TEXT("Offer all tank stock for sale"),
			TEXT("Reserve protects essential routes; full sale maximizes immediate volume."), ECountyCampaignDomain::FuelStation, ECountyBusinessType::GasStation, 1},
		{TEXT("gas_station-02-the-route-board"), TEXT("gas_station"), TEXT("Mile Marker Station"), TEXT("The Route Board"), TEXT("Owen Price"), TEXT("Mile Marker Station Forecourt"),
			TEXT("Dispense fuel to a vehicle and settle pump escrow."), TEXT("Add second shift coverage"), TEXT("Shorten posted hours"),
			TEXT("Second shift increases payroll and traffic; shorter hours conserve cash."), ECountyCampaignDomain::FuelStation, ECountyBusinessType::GasStation, 1},
		{TEXT("gas_station-03-a-new-road-home"), TEXT("gas_station"), TEXT("Mile Marker Station"), TEXT("A New Road Home"), TEXT("Owen Price"), TEXT("Mile Marker Shuttle Stop"),
			TEXT("Complete fuel & convenience station cycles."), TEXT("Build driver rest stop"), TEXT("Stay lean fuel-and-retail"),
			TEXT("Rest stop diversifies revenue; lean model keeps overhead low."), ECountyCampaignDomain::FuelStation, ECountyBusinessType::GasStation, 2},

		// 13. IRS (3)
		{TEXT("irs-01-a-return-with-a-question"), TEXT("irs"), TEXT("County Revenue Office"), TEXT("A Return With a Question"), TEXT("Examiner Cora Wynn"), TEXT("County Revenue Office"),
			TEXT("Compare firm ledger projection and open a period audit."), TEXT("Request voluntary correction"), TEXT("Open formal notice with deadline"),
			TEXT("Voluntary is collaborative; formal notice sets fixed appeal dates."), ECountyCampaignDomain::AgencyIRS, ECountyBusinessType::RetailStore, 1},
		{TEXT("irs-02-the-amended-ledger"), TEXT("irs"), TEXT("County Revenue Office"), TEXT("The Amended Ledger"), TEXT("Examiner Cora Wynn"), TEXT("Revenue Interview Room"),
			TEXT("Reconcile amended return without duplicate assessment."), TEXT("Close review on supported filing"), TEXT("Request one final statement"),
			TEXT("Closing accepts verified numbers; extra statement extends review."), ECountyCampaignDomain::AgencyIRS, ECountyBusinessType::RetailStore, 1},
		{TEXT("irs-03-a-fair-close"), TEXT("irs"), TEXT("County Revenue Office"), TEXT("A Fair Close"), TEXT("Examiner Cora Wynn"), TEXT("Revenue Review Desk"),
			TEXT("Submit independent audit review and close revenue period."), TEXT("Hold plain-language review call"), TEXT("Issue written final statement"),
			TEXT("Call answers questions live; written notice gives durable record."), ECountyCampaignDomain::AgencyIRS, ECountyBusinessType::RetailStore, 1},

		// 14. Landlord (3)
		{TEXT("landlord-01-the-walkthrough"), TEXT("landlord"), TEXT("Cedar Court Apartments"), TEXT("The Walkthrough"), TEXT("Nora Bell"), TEXT("Cedar Court Apartments"),
			TEXT("Complete rental maintenance and sign a tenant lease."), TEXT("Repair shared heater first"), TEXT("Fund two smaller unit repairs"),
			TEXT("Heater helps whole building; unit repairs boost individual renewals."), ECountyCampaignDomain::Landlord, ECountyBusinessType::Landlord, 1},
		{TEXT("landlord-02-the-renewal-letter"), TEXT("landlord"), TEXT("Cedar Court Apartments"), TEXT("The Renewal Letter"), TEXT("Nora Bell"), TEXT("Cedar Court Office"),
			TEXT("Collect scheduled rent once for the active period."), TEXT("Hold rent flat, delay cosmetics"), TEXT("Modest increase + repair schedule"),
			TEXT("Flat rent keeps affordability; funded increase accelerates repairs."), ECountyCampaignDomain::Landlord, ECountyBusinessType::Landlord, 1},
		{TEXT("landlord-03-a-home-that-holds"), TEXT("landlord"), TEXT("Cedar Court Apartments"), TEXT("A Home That Holds"), TEXT("Nora Bell"), TEXT("Cedar Court Courtyard"),
			TEXT("Sustain rental operations and publish funded reserve."), TEXT("Form tenant council"), TEXT("Hire full-time property manager"),
			TEXT("Council adds direct feedback; manager adds coverage."), ECountyCampaignDomain::Landlord, ECountyBusinessType::Landlord, 2},

		// 15. Laundromat (3)
		{TEXT("laundromat-01-open-machines"), TEXT("laundromat"), TEXT("Spin Cycle Laundry"), TEXT("Open Machines"), TEXT("Rosa Delgado"), TEXT("Spin Cycle Laundry"),
			TEXT("Stock detergent and complete a wash-and-dry cycle."), TEXT("Open immediately with 4 machines"), TEXT("Wait until all 6 machines ready"),
			TEXT("Early open earns cash now; waiting gives stronger launch."), ECountyCampaignDomain::BusinessCycle, ECountyBusinessType::Laundromat, 1},
		{TEXT("laundromat-02-a-lost-basket"), TEXT("laundromat"), TEXT("Spin Cycle Laundry"), TEXT("A Lost Basket"), TEXT("Rosa Delgado"), TEXT("Spin Cycle Folding Table"),
			TEXT("Complete second laundry service cycle and verify tickets."), TEXT("Refund immediately for goodwill"), TEXT("Hold charge while checking ticket"),
			TEXT("Refund builds trust; ticket check preserves ledger accuracy."), ECountyCampaignDomain::BusinessCycle, ECountyBusinessType::Laundromat, 2},
		{TEXT("laundromat-03-the-morning-window"), TEXT("laundromat"), TEXT("Spin Cycle Laundry"), TEXT("The Morning Window"), TEXT("Rosa Delgado"), TEXT("Spin Cycle Service Desk"),
			TEXT("Reconcile commercial laundry contract and utility costs."), TEXT("Dedicate 2 machines to shelter"), TEXT("Rotate shared block for walk-ins"),
			TEXT("Dedicated machines simplify billing; shared block stays flexible."), ECountyCampaignDomain::BusinessCycle, ECountyBusinessType::Laundromat, 3},

		// 16. Mayor (3)
		{TEXT("mayor-01-the-open-agenda"), TEXT("mayor"), TEXT("Town Hall Civic Plan"), TEXT("The Open Agenda"), TEXT("Mayor Evelyn Ward"), TEXT("County Hall Chamber"),
			TEXT("Own or operate a county business and publish civic agenda."), TEXT("Prioritize road and clinic study"), TEXT("Include small plaza pilot"),
			TEXT("Essential services get priority; plaza pilot gathers early feedback."), ECountyCampaignDomain::CivicPolicy, ECountyBusinessType::CarDealership, 1},
		{TEXT("mayor-02-the-promise-register"), TEXT("mayor"), TEXT("Town Hall Civic Plan"), TEXT("The Promise Register"), TEXT("Mayor Evelyn Ward"), TEXT("County Hall Budget Office"),
			TEXT("Commit funded capital or complete a public service review."), TEXT("Fund one complete project"), TEXT("Split between two pilot studies"),
			TEXT("One project finishes sooner; two pilots build broader evidence."), ECountyCampaignDomain::CivicPolicy, ECountyBusinessType::CarDealership, 1},
		{TEXT("mayor-03-a-county-that-reports-back"), TEXT("mayor"), TEXT("Town Hall Civic Plan"), TEXT("A County That Reports Back"), TEXT("Mayor Evelyn Ward"), TEXT("County Hall Public Gallery"),
			TEXT("Verify county milestone and update public ledger."), TEXT("Accept extension with inspection"), TEXT("Rescope for partial early opening"),
			TEXT("Extension protects full scope; partial opening serves earlier."), ECountyCampaignDomain::CivicPolicy, ECountyBusinessType::CarDealership, 1},

		// 17. Police (3)
		{TEXT("police-01-roll-call"), TEXT("police"), TEXT("County Sheriff Duty"), TEXT("Roll Call"), TEXT("Officer Sam Ortega"), TEXT("County Police Station"),
			TEXT("Open a police duty case with observable facts."), TEXT("Respond immediately solo"), TEXT("Request nearby NPC backup"),
			TEXT("Solo response is faster; backup keeps two sectors covered."), ECountyCampaignDomain::AgencyPolice, ECountyBusinessType::CarDealership, 1},
		{TEXT("police-02-the-shop-report"), TEXT("police"), TEXT("County Sheriff Duty"), TEXT("The Shop Report"), TEXT("Officer Sam Ortega"), TEXT("Maple Street Market"),
			TEXT("Record shop report and separate safety from civil payment."), TEXT("Facilitate voluntary info exchange"), TEXT("Issue case number and civil referral"),
			TEXT("Exchange resolves confusion fast; referral keeps police neutral."), ECountyCampaignDomain::AgencyPolice, ECountyBusinessType::RetailStore, 1},
		{TEXT("police-03-a-case-that-closes"), TEXT("police"), TEXT("County Sheriff Duty"), TEXT("A Case That Closes"), TEXT("Officer Sam Ortega"), TEXT("Police Review Room"),
			TEXT("Complete independent supervisor review of the case."), TEXT("Return report for correction"), TEXT("Close with uncertainty noted"),
			TEXT("Correction settles gaps; transparent note closes duty cleanly."), ECountyCampaignDomain::AgencyPolice, ECountyBusinessType::RetailStore, 1},

		// 18. Real Estate (3)
		{TEXT("real_estate-01-the-listing-book"), TEXT("real_estate"), TEXT("County Line Realty"), TEXT("The Listing Book"), TEXT("Nora Bell"), TEXT("County Line Realty"),
			TEXT("Verify deed authority and publish a property listing."), TEXT("Delay until full title verification"), TEXT("Publish marked preview listing"),
			TEXT("Delay prevents ambiguity; preview gauges buyer interest safely."), ECountyCampaignDomain::RealEstate, ECountyBusinessType::RealEstateBrokerage, 1},
		{TEXT("real_estate-02-the-offer-on-main"), TEXT("real_estate"), TEXT("County Line Realty"), TEXT("The Offer on Main"), TEXT("Nora Bell"), TEXT("County Line Meeting Room"),
			TEXT("Verify buyer escrow and close a brokerage sale."), TEXT("Recommend fast cash close"), TEXT("Recommend tenant transition plan"),
			TEXT("Fast close cuts carrying cost; transition protects tenants."), ECountyCampaignDomain::RealEstate, ECountyBusinessType::RealEstateBrokerage, 1},
		{TEXT("real_estate-03-a-neighborhood-plan"), TEXT("real_estate"), TEXT("County Line Realty"), TEXT("A Neighborhood Plan"), TEXT("Nora Bell"), TEXT("Main Street Development Parcel"),
			TEXT("Complete second real-estate closing respecting active leases."), TEXT("Accept smaller phased development"), TEXT("Sell as single larger project"),
			TEXT("Phasing preserves local tenants; single sale settles sooner."), ECountyCampaignDomain::RealEstate, ECountyBusinessType::RealEstateBrokerage, 2},

		// 19. Repair Shop (3)
		{TEXT("repair-01-the-queue-on-the-board"), TEXT("repair"), TEXT("Bell Street Repair"), TEXT("The Queue on the Board"), TEXT("Ruth Bell"), TEXT("Bell Street Repair"),
			TEXT("Diagnose a vehicle, reserve parts, and complete a bay repair."), TEXT("Prioritize essential fleet vehicle"), TEXT("Honor oldest private queue ticket"),
			TEXT("Fleet helps county transit; queue order honors commitments."), ECountyCampaignDomain::RepairShop, ECountyBusinessType::CarDealership, 1},
		{TEXT("repair-02-the-estimate-changed"), TEXT("repair"), TEXT("Bell Street Repair"), TEXT("The Estimate Changed"), TEXT("Ruth Bell"), TEXT("Bell Street Repair"),
			TEXT("Complete a warranty or approved work order."), TEXT("Pause work for fresh approval"), TEXT("Finish only authorized line item"),
			TEXT("Pausing protects consent; limited finish avoids extra billing."), ECountyCampaignDomain::RepairShop, ECountyBusinessType::CarDealership, 1},
		{TEXT("repair-03-the-shop-that-answers"), TEXT("repair"), TEXT("Bell Street Repair"), TEXT("The Shop That Answers"), TEXT("Ruth Bell"), TEXT("Bell Street Repair Yard"),
			TEXT("Close open tickets and fund parts reserve."), TEXT("Sign municipal fleet contract"), TEXT("Focus on walk-in & emergency bays"),
			TEXT("Fleet stabilizes demand; walk-ins keep higher bay flexibility."), ECountyCampaignDomain::RepairShop, ECountyBusinessType::CarDealership, 1},

		// 20. Restaurant (3)
		{TEXT("restaurant-01-an-honest-menu"), TEXT("restaurant"), TEXT("Lantern Room Kitchen"), TEXT("An Honest Menu"), TEXT("Rosa Delgado"), TEXT("Lantern Room Kitchen"),
			TEXT("Audit raw ingredients and complete first cooked meal service."), TEXT("Keep beloved low-margin dish"), TEXT("Launch stock-backed seasonal special"),
			TEXT("Regulars stay loyal; seasonal special reduces spoilage."), ECountyCampaignDomain::BusinessCycle, ECountyBusinessType::Restaurant, 1},
		{TEXT("restaurant-02-the-no-show-banquet"), TEXT("restaurant"), TEXT("Lantern Room Kitchen"), TEXT("The No-Show Banquet"), TEXT("Rosa Delgado"), TEXT("Lantern Room Dining Floor"),
			TEXT("Complete a second dining cycle and seat tables cleanly."), TEXT("Move banquet to smaller room"), TEXT("Reschedule when full hall is free"),
			TEXT("Smaller room keeps date; reschedule protects full seating."), ECountyCampaignDomain::BusinessCycle, ECountyBusinessType::Restaurant, 2},
		{TEXT("restaurant-03-a-place-at-closing"), TEXT("restaurant"), TEXT("Lantern Room Kitchen"), TEXT("A Place at Closing"), TEXT("Rosa Delgado"), TEXT("Lantern Room Front Steps"),
			TEXT("Settle payroll and supplier balances at closing."), TEXT("Renew with leaner footprint"), TEXT("Sell with staff transition plan"),
			TEXT("Renewal keeps independence; sale funds next venture."), ECountyCampaignDomain::BusinessCycle, ECountyBusinessType::Restaurant, 3},

		// 21. Restricted Crop (3)
		{TEXT("restricted_crop-01-a-license-in-review"), TEXT("restricted_crop"), TEXT("North Plot Cooperative"), TEXT("A License in Review"), TEXT("Beck Rowan"), TEXT("North Plot Cooperative"),
			TEXT("Verify botanical license status and run compliant production."), TEXT("Pause whole site during review"), TEXT("Continue only licensed ornamentals"),
			TEXT("Full pause is safest; narrow scope preserves approved work."), ECountyCampaignDomain::RestrictedBotanical, ECountyBusinessType::BotanicalCoop, 1},
		{TEXT("restricted_crop-02-the-boundary-map"), TEXT("restricted_crop"), TEXT("North Plot Cooperative"), TEXT("The Boundary Map"), TEXT("Beck Rowan"), TEXT("North Plot Office"),
			TEXT("Verify source lot records before shipping."), TEXT("Hold entire shipment"), TEXT("Split verified licensed portion"),
			TEXT("Hold simplifies ledger; split shipment serves partial demand."), ECountyCampaignDomain::RestrictedBotanical, ECountyBusinessType::BotanicalCoop, 2},
		{TEXT("restricted_crop-03-a-vote-for-the-next-season"), TEXT("restricted_crop"), TEXT("North Plot Cooperative"), TEXT("A Vote for the Next Season"), TEXT("Beck Rowan"), TEXT("North Plot Meeting Room"),
			TEXT("Settle co-op operations and record season vote."), TEXT("Reapply under revised license"), TEXT("Convert greenhouse to ornamentals"),
			TEXT("Reapplication retains specialty; conversion gives stability."), ECountyCampaignDomain::RestrictedBotanical, ECountyBusinessType::BotanicalCoop, 3},

		// 22. Restricted Lab (3)
		{TEXT("restricted_lab-01-the-sealed-room"), TEXT("restricted_lab"), TEXT("Old Glassworks Audit"), TEXT("The Sealed Room"), TEXT("Vale Mercer"), TEXT("Old Glassworks Records Office"),
			TEXT("Verify policy gate and reconcile sealed token ledger."), TEXT("Run two-person recount"), TEXT("Accept seal list with audit hold"),
			TEXT("Recount resolves gaps now; audit hold tracks follow-up."), ECountyCampaignDomain::RestrictedLab, ECountyBusinessType::SynthesisLab, 1},
		{TEXT("restricted_lab-02-a-worker-at-the-gate"), TEXT("restricted_lab"), TEXT("Old Glassworks Audit"), TEXT("A Worker at the Gate"), TEXT("Vale Mercer"), TEXT("Old Glassworks Visitor Lot"),
			TEXT("Verify worker records and air-scrubber compliance."), TEXT("Offer private records meeting"), TEXT("Publish closure statement first"),
			TEXT("Private meeting protects privacy; statement stops rumors."), ECountyCampaignDomain::RestrictedLab, ECountyBusinessType::SynthesisLab, 1},
		{TEXT("restricted_lab-03-the-last-ledger"), TEXT("restricted_lab"), TEXT("Old Glassworks Audit"), TEXT("The Last Ledger"), TEXT("Vale Mercer"), TEXT("County Records Annex"),
			TEXT("Submit independent review of lab records."), TEXT("Hold all records pending audit"), TEXT("Release verified employment records"),
			TEXT("Full hold preserves set; partial release helps workers."), ECountyCampaignDomain::RestrictedLab, ECountyBusinessType::SynthesisLab, 2},

		// 23. Retail (3)
		{TEXT("retail-01-a-shelf-for-everyone"), TEXT("retail"), TEXT("Maple Street Market"), TEXT("A Shelf for Everyone"), TEXT("Naomi Park"), TEXT("Maple Street Market"),
			TEXT("Stock shelves and check out first retail customer."), TEXT("Stock high-margin specialty goods"), TEXT("Stock requested household staples"),
			TEXT("Margin boosts early cash; staples build repeat foot traffic."), ECountyCampaignDomain::BusinessCycle, ECountyBusinessType::RetailStore, 1},
		{TEXT("retail-02-the-missing-pallet"), TEXT("retail"), TEXT("Maple Street Market"), TEXT("The Missing Pallet"), TEXT("Naomi Park"), TEXT("Market Receiving Bay"),
			TEXT("Reconcile receiving count and complete second retail cycle."), TEXT("Accept partial credit immediately"), TEXT("Hold invoice for full recount"),
			TEXT("Quick credit keeps shelves full; recount recovers full value."), ECountyCampaignDomain::BusinessCycle, ECountyBusinessType::RetailStore, 2},
		{TEXT("retail-03-a-market-that-remembers"), TEXT("retail"), TEXT("Maple Street Market"), TEXT("A Market That Remembers"), TEXT("Naomi Park"), TEXT("Market Front Counter"),
			TEXT("Fulfill weekly reservations and reconcile sales ledger."), TEXT("Match chain price on one staple"), TEXT("Launch cooperative weekly basket"),
			TEXT("Price match draws traffic; co-op basket secures repeat buyers."), ECountyCampaignDomain::BusinessCycle, ECountyBusinessType::RetailStore, 3},

		// 24. Synthesis Lab (3)
		{TEXT("synthesis_lab-01-a-patent-in-pencil"), TEXT("synthesis_lab"), TEXT("County Materials Studio"), TEXT("A Patent in Pencil"), TEXT("Beck Rowan"), TEXT("County Materials Studio"),
			TEXT("Verify policy authorization and submit bounded sample batch."), TEXT("Keep design co-owned locally"), TEXT("Grant fixed-term maker license"),
			TEXT("Co-ownership builds skills; term license funds equipment."), ECountyCampaignDomain::RestrictedLab, ECountyBusinessType::SynthesisLab, 1},
		{TEXT("synthesis_lab-02-the-wrong-label"), TEXT("synthesis_lab"), TEXT("County Materials Studio"), TEXT("The Wrong Label"), TEXT("Beck Rowan"), TEXT("Studio Inventory Room"),
			TEXT("Verify Air Scrubber safety and complete second batch."), TEXT("Reschedule demo for full batch"), TEXT("Demonstrate verified existing stock"),
			TEXT("Rescheduling shows full scope; existing stock holds date."), ECountyCampaignDomain::RestrictedLab, ECountyBusinessType::SynthesisLab, 2},
		{TEXT("synthesis_lab-03-a-studio-that-stays"), TEXT("synthesis_lab"), TEXT("County Materials Studio"), TEXT("A Studio That Stays"), TEXT("Beck Rowan"), TEXT("Studio Gallery"),
			TEXT("Close licensed order and fund next cycle."), TEXT("Time-limited exclusive license"), TEXT("Non-exclusive local access deal"),
			TEXT("Exclusivity pays more now; open deal spreads local adoption."), ECountyCampaignDomain::RestrictedLab, ECountyBusinessType::SynthesisLab, 3},

		// 25. Thief Scenario (3)
		{TEXT("thief_scenario-01-a-game-with-permission"), TEXT("thief_scenario"), TEXT("Lantern Festival Challenge"), TEXT("A Game With Permission"), TEXT("Jordan Pike"), TEXT("County Lantern Festival"),
			TEXT("Opt in to fictional prop challenge scenario."), TEXT("Run solo against the clock"), TEXT("Team up with NPC volunteer"),
			TEXT("Solo boosts personal score; team eases clock pressure."), ECountyCampaignDomain::ScenarioTheft, ECountyBusinessType::Arcade, 1},
		{TEXT("thief_scenario-02-the-honest-return"), TEXT("thief_scenario"), TEXT("Lantern Festival Challenge"), TEXT("The Honest Return"), TEXT("Jordan Pike"), TEXT("Festival Puzzle Room"),
			TEXT("Keep prop in bounded zone and notify marshal."), TEXT("Pause for marshal check"), TEXT("Restart with clearer prop label"),
			TEXT("Pausing protects record; restart helps volunteer clarity."), ECountyCampaignDomain::ScenarioTheft, ECountyBusinessType::Arcade, 1},
		{TEXT("thief_scenario-03-the-final-clue"), TEXT("thief_scenario"), TEXT("Lantern Festival Challenge"), TEXT("The Final Clue"), TEXT("Jordan Pike"), TEXT("Lantern Festival Stage"),
			TEXT("Return prop and claim bounded festival token."), TEXT("Keep cosmetic festival token"), TEXT("Donate reward to volunteer fund"),
			TEXT("Token unlocks cosmetic; donation funds future sessions."), ECountyCampaignDomain::ScenarioTheft, ECountyBusinessType::Arcade, 1},

		// 26. Utility (3)
		{TEXT("utility-01-the-outage-board"), TEXT("utility"), TEXT("County Utility Yard"), TEXT("The Outage Board"), TEXT("Mara Ellis"), TEXT("County Utility Yard"),
			TEXT("Place Utility Panel & Water Node on an owned business plot."), TEXT("Restore clinic & civic desk first"), TEXT("Restore largest residential block"),
			TEXT("Selected zone recovers first; other gets funded backup ETA."), ECountyCampaignDomain::CivicPolicy, ECountyBusinessType::Factory, 1},
		{TEXT("utility-02-a-meter-that-disagrees"), TEXT("utility"), TEXT("County Utility Yard"), TEXT("A Meter That Disagrees"), TEXT("Mara Ellis"), TEXT("Utility Service Office"),
			TEXT("Verify utility-connected equipment operation."), TEXT("Wait for independent meter reading"), TEXT("Issue provisional credit now"),
			TEXT("Reading is conclusive; credit protects customer during review."), ECountyCampaignDomain::CivicPolicy, ECountyBusinessType::Factory, 1},
		{TEXT("utility-03-a-rate-in-public"), TEXT("utility"), TEXT("County Utility Yard"), TEXT("A Rate in Public"), TEXT("Mara Ellis"), TEXT("Utility Hearing Room"),
			TEXT("Publish utility maintenance status and complete cycle."), TEXT("Small increase for grid upkeep"), TEXT("Defer expansion to hold rates"),
			TEXT("Increase funds reliability; deferral keeps bills lower."), ECountyCampaignDomain::CivicPolicy, ECountyBusinessType::Factory, 1},

		// 27. Wholesaler (3)
		{TEXT("wholesaler-01-a-count-before-credit"), TEXT("wholesaler"), TEXT("County Wholesale Depot"), TEXT("A Count Before Credit"), TEXT("Lena Cho"), TEXT("County Wholesale Depot"),
			TEXT("Fulfill a B2B supply contract or warehouse receipt."), TEXT("Freeze new credit during review"), TEXT("Accept cash-only orders"),
			TEXT("Freeze cuts exposure; cash-only keeps orders flowing."), ECountyCampaignDomain::WarehouseFreight, ECountyBusinessType::RetailStore, 1},
		{TEXT("wholesaler-02-the-small-buyers"), TEXT("wholesaler"), TEXT("County Wholesale Depot"), TEXT("The Small Buyers"), TEXT("Lena Cho"), TEXT("Wholesale Counter"),
			TEXT("Dispatch warehouse manifest to a local business plot."), TEXT("Reserve shared route for small shops"), TEXT("Accept guaranteed chain volume"),
			TEXT("Shared route supports independents; chain stabilizes volume."), ECountyCampaignDomain::WarehouseFreight, ECountyBusinessType::RetailStore, 1},
		{TEXT("wholesaler-03-the-depot-agreement"), TEXT("wholesaler"), TEXT("County Wholesale Depot"), TEXT("The Depot Agreement"), TEXT("Lena Cho"), TEXT("County Wholesale Depot"),
			TEXT("Close wholesale reconciliation and sign renewal."), TEXT("Renew with targeted bay upgrade"), TEXT("Relocate to lower-cost depot"),
			TEXT("Renewal keeps routes; relocation cuts fixed lease cost."), ECountyCampaignDomain::WarehouseFreight, ECountyBusinessType::RetailStore, 1},
	};
	return Chapters;
}
