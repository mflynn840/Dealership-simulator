// Copyright Epic Games, Inc. All Rights Reserved.

#include "Quests/CountyExtendedCampaignRuntime.h"

#include "Math/UnrealMathUtility.h"

DEFINE_LOG_CATEGORY(LogCountyExtQuest);

void UCountyExtendedCampaignRuntimeSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	ResetAndSeedCampaigns(7772026);
}

void UCountyExtendedCampaignRuntimeSubsystem::Deinitialize()
{
	OrderedCampaignKeys.Empty();
	ChapterDefs.Empty();
	OrderedChapterIds.Empty();
	ChapterStates.Empty();
	CompletionReceipts.Empty();
	StoryFlags.Empty();
	Factions.Empty();
	RepLog.Empty();
	RadiantContracts.Empty();
	RadiantSettlementReceipts.Empty();
	Super::Deinitialize();
}

void UCountyExtendedCampaignRuntimeSubsystem::ResetAndSeedCampaigns(int32 Seed)
{
	CurrentGameDay = 1;
	IdSequence = 1;
	TotalEarnedCashCents = 0;
	TotalEarnedXp = 0;

	OrderedCampaignKeys.Empty();
	ChapterDefs.Empty();
	OrderedChapterIds.Empty();
	ChapterStates.Empty();
	CompletionReceipts.Empty();
	StoryFlags.Empty();
	Factions.Empty();
	RepLog.Empty();
	RadiantContracts.Empty();
	RadiantSettlementReceipts.Empty();

	SeedFactions();
	SeedAllCampaignChapters();
	RefreshUnlocks();
	GenerateRadiantContracts(Seed, 8, CurrentGameDay);
}

void UCountyExtendedCampaignRuntimeSubsystem::SetCurrentGameDay(int32 NewGameDay)
{
	CurrentGameDay = FMath::Max(1, NewGameDay);
	ExpireOverdueRadiantContracts(CurrentGameDay);
}

FString UCountyExtendedCampaignRuntimeSubsystem::NextId(const FString& Prefix)
{
	return FString::Printf(TEXT("%s-%06lld"), *Prefix, IdSequence++);
}

// ============================================================================
// FACTIONS (8 COUNTY FACTIONS, -1000..+1000)
// ============================================================================

void UCountyExtendedCampaignRuntimeSubsystem::SeedFactions()
{
	auto AddF = [this](ECountyFactionId Id, const TCHAR* Name)
	{
		FCountyFactionStanding S;
		S.Faction = Id;
		S.DisplayName = Name;
		S.Score = 0;
		S.Tier = ECountyFactionTier::Neutral;
		Factions.Add(Id, S);
	};

	AddF(ECountyFactionId::Citizens, TEXT("County Citizens"));
	AddF(ECountyFactionId::Merchants, TEXT("Local Merchants Guild"));
	AddF(ECountyFactionId::Police, TEXT("County Police Department"));
	AddF(ECountyFactionId::Courts, TEXT("County Courthouse"));
	AddF(ECountyFactionId::TownHall, TEXT("Town Hall & Mayor"));
	AddF(ECountyFactionId::Regulators, TEXT("Inspectors & Regulators"));
	AddF(ECountyFactionId::Underworld, TEXT("Back-Alley Underworld"));
	AddF(ECountyFactionId::Press, TEXT("Enterprise County Press"));
}

ECountyFactionTier UCountyExtendedCampaignRuntimeSubsystem::ClassifyFactionTier(int32 Score)
{
	if (Score <= -500) { return ECountyFactionTier::Hostile; }
	if (Score <= -150) { return ECountyFactionTier::Unfriendly; }
	if (Score < 150) { return ECountyFactionTier::Neutral; }
	if (Score < 450) { return ECountyFactionTier::Friendly; }
	if (Score < 750) { return ECountyFactionTier::Allied; }
	return ECountyFactionTier::Trusted;
}

FCountyFactionStanding UCountyExtendedCampaignRuntimeSubsystem::GetFactionStanding(ECountyFactionId Faction) const
{
	if (const FCountyFactionStanding* Found = Factions.Find(Faction))
	{
		return *Found;
	}
	return FCountyFactionStanding();
}

TArray<FCountyFactionStanding> UCountyExtendedCampaignRuntimeSubsystem::GetAllFactionStandings() const
{
	TArray<FCountyFactionStanding> Out;
	Factions.GenerateValueArray(Out);
	return Out;
}

int32 UCountyExtendedCampaignRuntimeSubsystem::ApplyFactionRepDelta(ECountyFactionId Faction, int32 Delta, const FString& Reason)
{
	FCountyFactionStanding& S = Factions.FindOrAdd(Faction);
	S.Faction = Faction;
	S.Score = FMath::Clamp(S.Score + Delta, -1000, 1000);
	S.Tier = ClassifyFactionTier(S.Score);
	if (Delta > 0) { S.TotalPositiveGained += Delta; }
	else if (Delta < 0) { S.TotalNegativeLost += -Delta; }

	RepLog.Add(FString::Printf(TEXT("[Day %d] %s %+d (%s) -> %d"), CurrentGameDay, *S.DisplayName, Delta, *Reason, S.Score));
	return S.Score;
}

// ============================================================================
// CATALOG REGISTRATION (28 CAMPAIGNS / 84 CHAPTERS)
// ============================================================================

void UCountyExtendedCampaignRuntimeSubsystem::AddChapter(
	FName ChapterId,
	FName CampaignKey,
	const FString& CampaignTitle,
	ECountyExtQuestCategory Category,
	int32 ChapterIndex,
	const FString& ChapterTitle,
	const FString& ContactName,
	const FString& Location,
	const FString& Objective,
	const FString& ChoiceAText,
	const FString& ChoiceBText,
	const FString& ConsequenceSummary,
	FName PrerequisiteChapterId,
	FName ChoiceAFlag,
	FName ChoiceBFlag,
	int64 RewardCashCents,
	int32 RewardXp,
	ECountyFactionId PrimaryFactionA,
	int32 PrimaryDeltaA,
	ECountyFactionId SecondaryFactionA,
	int32 SecondaryDeltaA,
	ECountyFactionId PrimaryFactionB,
	int32 PrimaryDeltaB,
	ECountyFactionId SecondaryFactionB,
	int32 SecondaryDeltaB)
{
	if (!OrderedCampaignKeys.Contains(CampaignKey))
	{
		OrderedCampaignKeys.Add(CampaignKey);
	}

	FCountyExtQuestChapterDef Def;
	Def.ChapterId = ChapterId;
	Def.CampaignKey = CampaignKey;
	Def.CampaignTitle = CampaignTitle;
	Def.Category = Category;
	Def.ChapterIndex = ChapterIndex;
	Def.ChapterTitle = ChapterTitle;
	Def.ContactName = ContactName;
	Def.Location = Location;
	Def.Objective = Objective;
	Def.ChoiceAText = ChoiceAText;
	Def.ChoiceBText = ChoiceBText;
	Def.ConsequenceSummary = ConsequenceSummary;
	Def.PrerequisiteChapterId = PrerequisiteChapterId;
	Def.ChoiceAFlag = ChoiceAFlag;
	Def.ChoiceBFlag = ChoiceBFlag;
	Def.RewardCashCents = RewardCashCents;
	Def.RewardXp = RewardXp;

	Def.ChoiceARepDeltas.Add({ PrimaryFactionA, PrimaryDeltaA });
	if (SecondaryDeltaA != 0)
	{
		Def.ChoiceARepDeltas.Add({ SecondaryFactionA, SecondaryDeltaA });
	}
	Def.ChoiceBRepDeltas.Add({ PrimaryFactionB, PrimaryDeltaB });
	if (SecondaryDeltaB != 0)
	{
		Def.ChoiceBRepDeltas.Add({ SecondaryFactionB, SecondaryDeltaB });
	}

	ChapterDefs.Add(ChapterId, Def);
	OrderedChapterIds.Add(ChapterId);

	FCountyExtQuestChapterState State;
	State.ChapterId = ChapterId;
	State.Status = PrerequisiteChapterId.IsNone() ? ECountyExtQuestStatus::Available : ECountyExtQuestStatus::Locked;
	State.ObjectiveStepsDone = 0;
	State.ObjectiveStepsRequired = 1;
	ChapterStates.Add(ChapterId, State);
}

void UCountyExtendedCampaignRuntimeSubsystem::SeedAllCampaignChapters()
{
	using EC = ECountyExtQuestCategory;
	using EF = ECountyFactionId;

	// ---- 1. ARCADE (High Score, Small Town) ----
	AddChapter(TEXT("arcade-01-quarter-after-quarter"), TEXT("Arcade"), TEXT("High Score, Small Town"), EC::Business, 1,
		TEXT("Quarter After Quarter"), TEXT("Alex Chen"), TEXT("Pixel Pier Arcade"),
		TEXT("Verify machines, post the fee, and set an accessible group reservation."),
		TEXT("Offer a discounted school group block"), TEXT("Keep standard sessions and fund a new cabinet"),
		TEXT("Group block builds recurring visits; new cabinet attracts variety-seekers and upkeep."),
		NAME_None, TEXT("ARCADE_GROUP_BLOCK"), TEXT("ARCADE_NEW_CABINET"), 25000, 120,
		EF::Citizens, 35, EF::Merchants, 10, EF::Merchants, 30, EF::Citizens, 5);
	AddChapter(TEXT("arcade-02-the-broken-cabinet"), TEXT("Arcade"), TEXT("High Score, Small Town"), EC::Business, 2,
		TEXT("The Broken Cabinet"), TEXT("Alex Chen"), TEXT("Pixel Pier Game Floor"),
		TEXT("Record the interruption, offer the stated remedy, and create a parts-backed repair ticket."),
		TEXT("Refund unused time immediately"), TEXT("Extend the session on a confirmed future date"),
		TEXT("Refund closes the issue now; future booking preserves goodwill but commits capacity."),
		TEXT("arcade-01-quarter-after-quarter"), TEXT("ARCADE_REFUNDED"), TEXT("ARCADE_RETURN_BOOKING"), 32000, 150,
		EF::Citizens, 40, EF::Press, 10, EF::Merchants, 25, EF::Citizens, 20);
	AddChapter(TEXT("arcade-03-a-new-kind-of-high-score"), TEXT("Arcade"), TEXT("High Score, Small Town"), EC::Business, 3,
		TEXT("A New Kind of High Score"), TEXT("Alex Chen"), TEXT("Pixel Pier Tournament Stage"),
		TEXT("Design an original tournament with a fixed fee, published schedule, and community rules."),
		TEXT("Run a competitive community bracket"), TEXT("Host a cooperative team challenge"),
		TEXT("Bracket supports rivalry; team format improves inclusion and group bookings."),
		TEXT("arcade-02-the-broken-cabinet"), TEXT("ARCADE_BRACKET"), TEXT("ARCADE_TEAM_CHALLENGE"), 48000, 220,
		EF::Press, 30, EF::Merchants, 25, EF::Citizens, 45, EF::TownHall, 15);

	// ---- 2. BOTANICAL CO-OP (A Shared Harvest) ----
	AddChapter(TEXT("botanical_coop-01-the-cooperative-charter"), TEXT("BotanicalCoop"), TEXT("A Shared Harvest"), EC::Business, 1,
		TEXT("The Cooperative Charter"), TEXT("Beck Rowan"), TEXT("Juniper House Co-op"),
		TEXT("Review the charter, assign shares, and accept one bounded contract with a visible inventory ledger."),
		TEXT("Give every grower an equal vote"), TEXT("Weight votes by recorded ownership share"),
		TEXT("Equal voting broadens participation; weighted voting reflects capital investment."),
		NAME_None, TEXT("BOTCOOP_EQUAL_VOTE"), TEXT("BOTCOOP_WEIGHTED_VOTE"), 30000, 130,
		EF::Citizens, 35, EF::TownHall, 10, EF::Merchants, 35, EF::Regulators, 10);
	AddChapter(TEXT("botanical_coop-02-the-label-dispute"), TEXT("BotanicalCoop"), TEXT("A Shared Harvest"), EC::Business, 2,
		TEXT("The Label Dispute"), TEXT("Beck Rowan"), TEXT("Juniper House Packing Room"),
		TEXT("Hold the lot, reconcile its source record, and publish a corrected label before shipping."),
		TEXT("Delay shipment for member review"), TEXT("Ship under a verified neutral description"),
		TEXT("Review protects confidence; neutral label meets the date without unsupported claims."),
		TEXT("botanical_coop-01-the-cooperative-charter"), TEXT("BOTCOOP_MEMBER_REVIEW"), TEXT("BOTCOOP_NEUTRAL_LABEL"), 38000, 160,
		EF::Regulators, 35, EF::Citizens, 15, EF::Merchants, 30, EF::Regulators, 15);
	AddChapter(TEXT("botanical_coop-03-the-member-vote"), TEXT("BotanicalCoop"), TEXT("A Shared Harvest"), EC::Business, 3,
		TEXT("The Member Vote"), TEXT("Beck Rowan"), TEXT("Juniper House Meeting Room"),
		TEXT("Present a capacity forecast, record a member vote, and set an exit clause."),
		TEXT("Accept a smaller guaranteed order"), TEXT("Reserve capacity for several local buyers"),
		TEXT("Guaranteed order stabilizes staffing; multiple buyers reduce concentration risk."),
		TEXT("botanical_coop-02-the-label-dispute"), TEXT("BOTCOOP_GUARANTEED_ORDER"), TEXT("BOTCOOP_MULTI_BUYER"), 52000, 230,
		EF::Merchants, 30, EF::Citizens, 20, EF::Citizens, 40, EF::TownHall, 20);

	// ---- 3. CONTRACTOR (Blueprint for Us) ----
	AddChapter(TEXT("contractor-01-the-bid-on-paper"), TEXT("Contractor"), TEXT("Blueprint for Us"), EC::Business, 1,
		TEXT("The Bid on Paper"), TEXT("Inez Morales"), TEXT("Learning Annex Parcel"),
		TEXT("Inspect the plan version, price materials and labor, and submit a funded milestone bid."),
		TEXT("Quote the premium finish"), TEXT("Offer durable standard finish and fund accessibility"),
		TEXT("Premium wins design preference; standard finish supports a more accessible route."),
		NAME_None, TEXT("CONTRACTOR_PREMIUM"), TEXT("CONTRACTOR_ACCESSIBLE"), 45000, 140,
		EF::Merchants, 30, EF::Press, 10, EF::Citizens, 40, EF::TownHall, 20);
	AddChapter(TEXT("contractor-02-the-change-order"), TEXT("Contractor"), TEXT("Blueprint for Us"), EC::Business, 2,
		TEXT("The Change Order"), TEXT("Inez Morales"), TEXT("Learning Annex Worksite"),
		TEXT("Record the approved revision, reserve materials, and pass inspection before requesting payment."),
		TEXT("Reduce decorative scope to hold date"), TEXT("Request a schedule extension"),
		TEXT("Rescoping opens sooner; extension preserves approved design."),
		TEXT("contractor-01-the-bid-on-paper"), TEXT("CONTRACTOR_RESCOPED"), TEXT("CONTRACTOR_EXTENDED"), 55000, 180,
		EF::TownHall, 30, EF::Regulators, 15, EF::Press, 20, EF::Regulators, 25);
	AddChapter(TEXT("contractor-03-the-open-door"), TEXT("Contractor"), TEXT("Blueprint for Us"), EC::Business, 3,
		TEXT("The Open Door"), TEXT("Inez Morales"), TEXT("Learning Annex Entrance"),
		TEXT("Complete the punch list, submit the inspection record, and settle the milestone."),
		TEXT("Hold opening briefly for final repair"), TEXT("Open with documented follow-up holdback"),
		TEXT("Repair closes cleanly; follow-up permits early limited use."),
		TEXT("contractor-02-the-change-order"), TEXT("CONTRACTOR_FULL_REPAIR"), TEXT("CONTRACTOR_HOLDBACK_OPEN"), 75000, 260,
		EF::Regulators, 40, EF::Citizens, 25, EF::Merchants, 35, EF::TownHall, 20);

	// ---- 4. DOCTORS OFFICE (Open Doors) ----
	AddChapter(TEXT("doctors_office-01-the-first-appointment"), TEXT("DoctorsOffice"), TEXT("Open Doors"), EC::Business, 1,
		TEXT("The First Appointment"), TEXT("Dr. Emi Sato"), TEXT("Cedar Clinic Reception"),
		TEXT("Verify consent, supplies, and station availability; publish a service slot and funding source."),
		TEXT("Honor scheduled booking first"), TEXT("Reserve one station for essential walk-ins"),
		TEXT("First avoids cancellation; reserved station improves community access."),
		NAME_None, TEXT("CLINIC_BOOKING_FIRST"), TEXT("CLINIC_WALKIN_SLOT"), 40000, 140,
		EF::Merchants, 20, EF::Regulators, 15, EF::Citizens, 45, EF::TownHall, 15);
	AddChapter(TEXT("doctors_office-02-a-bill-in-plain-language"), TEXT("DoctorsOffice"), TEXT("Open Doors"), EC::Business, 2,
		TEXT("A Bill in Plain Language"), TEXT("Dr. Emi Sato"), TEXT("Cedar Clinic Billing Desk"),
		TEXT("Reconcile the visit, validate coverage, and issue one corrected statement or refund."),
		TEXT("Pause billing until payer responds"), TEXT("Settle only the undisputed amount with consent"),
		TEXT("Pause prevents errors; partial settlement keeps cashflow moving."),
		TEXT("doctors_office-01-the-first-appointment"), TEXT("CLINIC_BILL_PAUSE"), TEXT("CLINIC_PARTIAL_SETTLE"), 46000, 170,
		EF::Citizens, 40, EF::Press, 15, EF::Merchants, 25, EF::Regulators, 20);
	AddChapter(TEXT("doctors_office-03-a-clinic-that-can-stay-open"), TEXT("DoctorsOffice"), TEXT("Open Doors"), EC::Business, 3,
		TEXT("A Clinic That Can Stay Open"), TEXT("Dr. Emi Sato"), TEXT("Cedar Clinic Courtyard"),
		TEXT("Close outstanding balances, publish service hours, and select a sustainable capacity plan."),
		TEXT("Accept the county contract"), TEXT("Fund a private hardship reserve"),
		TEXT("County contract guarantees covered visits; reserve keeps flexibility."),
		TEXT("doctors_office-02-a-bill-in-plain-language"), TEXT("CLINIC_COUNTY_CONTRACT"), TEXT("CLINIC_HARDSHIP_RESERVE"), 68000, 250,
		EF::TownHall, 40, EF::Regulators, 25, EF::Citizens, 45, EF::Merchants, 20);

	// ---- 5. FACTORY (Night Shift Promise) ----
	AddChapter(TEXT("factory-01-a-line-with-limits"), TEXT("Factory"), TEXT("Night Shift Promise"), EC::Business, 1,
		TEXT("A Line With Limits"), TEXT("June Foster"), TEXT("County Packaging Works"),
		TEXT("Check stock, machine capacity, and staffing; publish a fulfillable quantity."),
		TEXT("Accept a smaller order"), TEXT("Negotiate staged delivery dates"),
		TEXT("Small order ships sooner; staged delivery secures the full contract."),
		NAME_None, TEXT("FACTORY_SMALL_ORDER"), TEXT("FACTORY_STAGED_DELIVERY"), 42000, 140,
		EF::Regulators, 25, EF::Citizens, 15, EF::Merchants, 40, EF::Citizens, 10);
	AddChapter(TEXT("factory-02-the-quiet-alarm"), TEXT("Factory"), TEXT("Night Shift Promise"), EC::Business, 2,
		TEXT("The Quiet Alarm"), TEXT("June Foster"), TEXT("Packaging Works Floor"),
		TEXT("Pause the affected queue, create a repair task, and reassign staff to authorized work."),
		TEXT("Use overtime after clearance"), TEXT("Renegotiate the delivery window"),
		TEXT("Overtime recovers time at higher cost; renegotiation protects crew and margin."),
		TEXT("factory-01-a-line-with-limits"), TEXT("FACTORY_OVERTIME"), TEXT("FACTORY_RENEGOTIATED"), 50000, 175,
		EF::Merchants, 35, EF::Citizens, 10, EF::Citizens, 35, EF::Regulators, 20);
	AddChapter(TEXT("factory-03-the-delivered-count"), TEXT("Factory"), TEXT("Night Shift Promise"), EC::Business, 3,
		TEXT("The Delivered Count"), TEXT("June Foster"), TEXT("Packaging Works Loading Bay"),
		TEXT("Reconcile finished goods with the shipment, close the order, and choose upgrade or reserve."),
		TEXT("Expand one production station"), TEXT("Build a cash reserve for slow weeks"),
		TEXT("Expansion increases throughput; reserve improves resilience and solvency."),
		TEXT("factory-02-the-quiet-alarm"), TEXT("FACTORY_EXPAND_STATION"), TEXT("FACTORY_CASH_RESERVE"), 72000, 260,
		EF::Merchants, 40, EF::TownHall, 15, EF::Regulators, 30, EF::Citizens, 20);

	// ---- 6. FARM (Weather Between Rows) ----
	AddChapter(TEXT("farm-01-the-season-ledger"), TEXT("Farm"), TEXT("Weather Between Rows"), EC::Business, 1,
		TEXT("The Season Ledger"), TEXT("Dottie Reed"), TEXT("Red Barn Cooperative"),
		TEXT("Review plot capacity, labor, and orders; publish a realistic delivery forecast."),
		TEXT("Prioritize the school order"), TEXT("Divide the batch among local buyers"),
		TEXT("School batch is dependable; smaller shares reach more households."),
		NAME_None, TEXT("FARM_SCHOOL_BATCH"), TEXT("FARM_LOCAL_SHARES"), 28000, 125,
		EF::TownHall, 30, EF::Citizens, 20, EF::Citizens, 35, EF::Merchants, 20);
	AddChapter(TEXT("farm-02-the-shared-water-window"), TEXT("Farm"), TEXT("Weather Between Rows"), EC::Business, 2,
		TEXT("The Shared Water Window"), TEXT("Dottie Reed"), TEXT("Co-op Utility Board"),
		TEXT("Reconcile the meter, contact the utility, and schedule only confirmed capacity."),
		TEXT("Take the next available slot solo"), TEXT("Share the slot with the neighboring farm"),
		TEXT("Solo protects order; sharing preserves neighbor relationship."),
		TEXT("farm-01-the-season-ledger"), TEXT("FARM_SOLO_WATER"), TEXT("FARM_SHARED_WATER"), 36000, 160,
		EF::Merchants, 30, EF::Regulators, 10, EF::Citizens, 45, EF::TownHall, 15);
	AddChapter(TEXT("farm-03-a-table-at-the-fair"), TEXT("Farm"), TEXT("Weather Between Rows"), EC::Business, 3,
		TEXT("A Table at the Fair"), TEXT("Dottie Reed"), TEXT("County Harvest Fair"),
		TEXT("Fulfill verified orders, close the season ledger, and vote on a co-op reserve."),
		TEXT("Sell available batch at the fair"), TEXT("Fulfill signed local deliveries first"),
		TEXT("Fair boosts immediate cash; local deliveries build durable trust."),
		TEXT("farm-02-the-shared-water-window"), TEXT("FARM_FAIR_SALE"), TEXT("FARM_LOCAL_CONTRACTS"), 52000, 230,
		EF::Press, 30, EF::Merchants, 20, EF::Merchants, 35, EF::Citizens, 30);

	// ---- 7. GAS STATION (Mile Marker) ----
	AddChapter(TEXT("gas_station-01-the-first-delivery"), TEXT("GasStation"), TEXT("Mile Marker"), EC::Business, 1,
		TEXT("The First Delivery"), TEXT("Owen Price"), TEXT("Mile Marker Station"),
		TEXT("Inspect the tank ledger, accept a confirmed delivery, and post a documented price."),
		TEXT("Reserve a small essential allocation"), TEXT("Sell all available stock at posted price"),
		TEXT("Reserve supports essential routes; full sale maximizes immediate turnover."),
		NAME_None, TEXT("GAS_ESSENTIAL_RESERVE"), TEXT("GAS_OPEN_SALE"), 32000, 130,
		EF::TownHall, 30, EF::Police, 15, EF::Merchants, 35, EF::Citizens, 10);
	AddChapter(TEXT("gas_station-02-the-route-board"), TEXT("GasStation"), TEXT("Mile Marker"), EC::Business, 2,
		TEXT("The Route Board"), TEXT("Owen Price"), TEXT("Mile Marker Station Forecourt"),
		TEXT("Set a shift, replenish confirmed goods, and publish the detour service notice."),
		TEXT("Pay for a temporary second shift"), TEXT("Shorten the posted operating hours"),
		TEXT("Extra coverage raises payroll and sales; limited hours preserve cash."),
		TEXT("gas_station-01-the-first-delivery"), TEXT("GAS_SECOND_SHIFT"), TEXT("GAS_SHORT_HOURS"), 40000, 165,
		EF::Citizens, 35, EF::Merchants, 15, EF::Merchants, 20, EF::Regulators, 15);
	AddChapter(TEXT("gas_station-03-a-new-road-home"), TEXT("GasStation"), TEXT("Mile Marker"), EC::Business, 3,
		TEXT("A New Road Home"), TEXT("Owen Price"), TEXT("Mile Marker Shuttle Stop"),
		TEXT("Negotiate the service agreement, fund an upgrade, and verify opening hours."),
		TEXT("Build a small driver rest stop"), TEXT("Remain a lean fuel-and-retail site"),
		TEXT("Rest stop diversifies traffic; lean site keeps overhead minimal."),
		TEXT("gas_station-02-the-route-board"), TEXT("GAS_REST_STOP"), TEXT("GAS_LEAN_SITE"), 58000, 240,
		EF::Citizens, 40, EF::TownHall, 25, EF::Merchants, 35, EF::Regulators, 10);

	// ---- 8. LANDLORD (Keys to Winter) ----
	AddChapter(TEXT("landlord-01-the-walkthrough"), TEXT("Landlord"), TEXT("Keys to Winter"), EC::Business, 1,
		TEXT("The Walkthrough"), TEXT("Nora Bell"), TEXT("Cedar Court Apartments"),
		TEXT("Inspect common areas, create the repair task, and reconcile leases and deposits."),
		TEXT("Repair the shared building heater first"), TEXT("Fund two smaller individual unit repairs"),
		TEXT("Heater helps the whole building; unit work boosts specific renewals."),
		NAME_None, TEXT("LANDLORD_HEATER_FIRST"), TEXT("LANDLORD_UNIT_REPAIRS"), 36000, 130,
		EF::Citizens, 40, EF::Regulators, 20, EF::Merchants, 25, EF::Citizens, 15);
	AddChapter(TEXT("landlord-02-the-renewal-letter"), TEXT("Landlord"), TEXT("Keys to Winter"), EC::Business, 2,
		TEXT("The Renewal Letter"), TEXT("Nora Bell"), TEXT("Cedar Court Office"),
		TEXT("Review operating costs, offer a plain-language renewal, and document lease changes."),
		TEXT("Hold rent and delay cosmetic work"), TEXT("Modest increase with funded repair schedule"),
		TEXT("Flat rent preserves affordability; modest increase funds repairs."),
		TEXT("landlord-01-the-walkthrough"), TEXT("LANDLORD_RENT_HOLD"), TEXT("LANDLORD_REPAIR_SCHEDULE"), 42000, 165,
		EF::Citizens, 45, EF::Press, 15, EF::Merchants, 30, EF::Regulators, 20);
	AddChapter(TEXT("landlord-03-a-home-that-holds"), TEXT("Landlord"), TEXT("Keys to Winter"), EC::Business, 3,
		TEXT("A Home That Holds"), TEXT("Nora Bell"), TEXT("Cedar Court Courtyard"),
		TEXT("Finish outstanding work, publish the funded reserve, and record tenant choices."),
		TEXT("Create a resident council"), TEXT("Hire a full-time property manager"),
		TEXT("Council adds direct accountability; manager speeds response."),
		TEXT("landlord-02-the-renewal-letter"), TEXT("LANDLORD_COUNCIL"), TEXT("LANDLORD_MANAGER"), 60000, 240,
		EF::Citizens, 45, EF::TownHall, 20, EF::Merchants, 35, EF::Regulators, 15);

	// ---- 9. LAUNDROMAT (Spin Cycle) ----
	AddChapter(TEXT("laundromat-01-open-machines"), TEXT("Laundromat"), TEXT("Spin Cycle"), EC::Business, 1,
		TEXT("Open Machines"), TEXT("Rosa Delgado"), TEXT("Spin Cycle Laundry"),
		TEXT("Verify machine status, create repair tasks, and post accurate capacity."),
		TEXT("Open early with four working machines"), TEXT("Delay until the sixth machine is ready"),
		TEXT("Early open earns cash with clear limits; delay delivers a stronger launch."),
		NAME_None, TEXT("LAUNDRY_EARLY_OPEN"), TEXT("LAUNDRY_FULL_LAUNCH"), 24000, 115,
		EF::Merchants, 25, EF::Citizens, 15, EF::Citizens, 35, EF::Regulators, 10);
	AddChapter(TEXT("laundromat-02-a-lost-basket"), TEXT("Laundromat"), TEXT("Spin Cycle"), EC::Business, 2,
		TEXT("A Lost Basket"), TEXT("Rosa Delgado"), TEXT("Spin Cycle Folding Table"),
		TEXT("Match the ticket, contact the customer, and resolve the service charge."),
		TEXT("Refund the disputed fee immediately"), TEXT("Hold fee pending quick ticket audit"),
		TEXT("Immediate refund favors trust; audit protects record integrity."),
		TEXT("laundromat-01-open-machines"), TEXT("LAUNDRY_FAST_REFUND"), TEXT("LAUNDRY_TICKET_AUDIT"), 30000, 145,
		EF::Citizens, 40, EF::Press, 10, EF::Merchants, 25, EF::Regulators, 15);
	AddChapter(TEXT("laundromat-03-the-morning-window"), TEXT("Laundromat"), TEXT("Spin Cycle"), EC::Business, 3,
		TEXT("The Morning Window"), TEXT("Rosa Delgado"), TEXT("Spin Cycle Service Desk"),
		TEXT("Compare costs and machine capacity, publish hours, and reconcile a week of service."),
		TEXT("Reserve two machines for shelter contract"), TEXT("Rotate a shared block with walk-ins"),
		TEXT("Dedicated machines simplify contract; shared block keeps flexibility."),
		TEXT("laundromat-02-a-lost-basket"), TEXT("LAUNDRY_DEDICATED_BLOCK"), TEXT("LAUNDRY_SHARED_BLOCK"), 44000, 210,
		EF::TownHall, 30, EF::Citizens, 30, EF::Merchants, 30, EF::Citizens, 15);

	// ---- 10. REAL ESTATE (The Right Place) ----
	AddChapter(TEXT("real_estate-01-the-listing-book"), TEXT("RealEstate"), TEXT("The Right Place"), EC::Business, 1,
		TEXT("The Listing Book"), TEXT("Nora Bell"), TEXT("County Line Realty"),
		TEXT("Verify owner authority, disclose the lease, and publish only supported facts."),
		TEXT("Delay until title is fully verified"), TEXT("Publish marked preview without accepting offers"),
		TEXT("Delay removes ambiguity; preview gathers interest safely."),
		NAME_None, TEXT("REALTY_TITLE_FIRST"), TEXT("REALTY_PREVIEW"), 45000, 140,
		EF::Courts, 30, EF::Regulators, 20, EF::Merchants, 35, EF::Press, 10);
	AddChapter(TEXT("real_estate-02-the-offer-on-main"), TEXT("RealEstate"), TEXT("The Right Place"), EC::Business, 2,
		TEXT("The Offer on Main"), TEXT("Nora Bell"), TEXT("County Line Realty Meeting Room"),
		TEXT("Verify funds, compare signed terms, and present both offers neutrally."),
		TEXT("Recommend the fast cash close"), TEXT("Recommend stronger tenant transition plan"),
		TEXT("Fast close cuts carry cost; transition plan protects tenants."),
		TEXT("real_estate-01-the-listing-book"), TEXT("REALTY_FAST_CLOSE"), TEXT("REALTY_TENANT_PLAN"), 56000, 185,
		EF::Merchants, 40, EF::TownHall, 10, EF::Citizens, 40, EF::Press, 20);
	AddChapter(TEXT("real_estate-03-a-neighborhood-plan"), TEXT("RealEstate"), TEXT("The Right Place"), EC::Business, 3,
		TEXT("A Neighborhood Plan"), TEXT("Nora Bell"), TEXT("Main Street Development Parcel"),
		TEXT("Post notice, record feedback, and close only a funded offer respecting leases."),
		TEXT("Accept a smaller phased plan"), TEXT("Sell for one larger unified project"),
		TEXT("Phasing preserves local tenants; single sale settles owner sooner."),
		TEXT("real_estate-02-the-offer-on-main"), TEXT("REALTY_PHASED_PLAN"), TEXT("REALTY_SINGLE_SALE"), 82000, 275,
		EF::Citizens, 40, EF::TownHall, 25, EF::Merchants, 45, EF::TownHall, 20);

	// ---- 11. RESTAURANT (The Last Table) ----
	AddChapter(TEXT("restaurant-01-an-honest-menu"), TEXT("Restaurant"), TEXT("The Last Table"), EC::Business, 1,
		TEXT("An Honest Menu"), TEXT("Rosa Delgado"), TEXT("Lantern Room Kitchen"),
		TEXT("Audit ingredients, publish a smaller menu, and schedule the first shift."),
		TEXT("Keep the beloved low-margin dish"), TEXT("Replace with seasonal stock-backed special"),
		TEXT("Regulars react differently; stock and waste determine final margin."),
		NAME_None, TEXT("REST_LEGACY_DISH"), TEXT("REST_SEASONAL_SPECIAL"), 30000, 130,
		EF::Citizens, 40, EF::Press, 10, EF::Merchants, 35, EF::Regulators, 10);
	AddChapter(TEXT("restaurant-02-the-no-show-banquet"), TEXT("Restaurant"), TEXT("The Last Table"), EC::Business, 2,
		TEXT("The No-Show Banquet"), TEXT("Rosa Delgado"), TEXT("Lantern Room Dining Floor"),
		TEXT("Resolve the reservation, protect the correct deposit, and stage a service plan."),
		TEXT("Move fundraiser to a smaller room"), TEXT("Delay until the full dining room is free"),
		TEXT("Smaller room preserves date; delay keeps full seating plan."),
		TEXT("restaurant-01-an-honest-menu"), TEXT("REST_SMALL_ROOM"), TEXT("REST_DELAYED_BANQUET"), 38000, 165,
		EF::TownHall, 25, EF::Citizens, 25, EF::Merchants, 30, EF::Press, 15);
	AddChapter(TEXT("restaurant-03-a-place-at-closing"), TEXT("Restaurant"), TEXT("The Last Table"), EC::Business, 3,
		TEXT("A Place at Closing"), TEXT("Rosa Delgado"), TEXT("Lantern Room Front Steps"),
		TEXT("Review the offer, settle payroll and suppliers, and record a signed operating decision."),
		TEXT("Renew with a smaller footprint"), TEXT("Sell with a staff transition plan"),
		TEXT("Renewal keeps independence; sale funds a new chapter."),
		TEXT("restaurant-02-the-no-show-banquet"), TEXT("REST_RENEW_INDEPENDENT"), TEXT("REST_SELL_TRANSITION"), 58000, 240,
		EF::Citizens, 35, EF::Press, 25, EF::Merchants, 40, EF::TownHall, 15);

	// ---- 12. RETAIL (The Long Shelf) ----
	AddChapter(TEXT("retail-01-a-shelf-for-everyone"), TEXT("Retail"), TEXT("The Long Shelf"), EC::Business, 1,
		TEXT("A Shelf for Everyone"), TEXT("Naomi Park"), TEXT("Maple Street Market"),
		TEXT("Audit the stockroom, reconcile shelf quantities, and publish an opening price list."),
		TEXT("Stock high-margin specialty goods first"), TEXT("Stock everyday essentials locals asked for"),
		TEXT("Shifts early cash vs customer trust while stock stays finite."),
		NAME_None, TEXT("RETAIL_HIGH_MARGIN"), TEXT("RETAIL_ESSENTIALS"), 28000, 125,
		EF::Merchants, 35, EF::TownHall, 5, EF::Citizens, 45, EF::Press, 10);
	AddChapter(TEXT("retail-02-the-missing-pallet"), TEXT("Retail"), TEXT("The Long Shelf"), EC::Business, 2,
		TEXT("The Missing Pallet"), TEXT("Naomi Park"), TEXT("Market Receiving Bay"),
		TEXT("Compare invoice, receiving count, and driver receipt; file one corrected dispute."),
		TEXT("Accept a partial credit now"), TEXT("Hold account for a full recount"),
		TEXT("Quick credit keeps shelves stocked; recount recovers full value."),
		TEXT("retail-01-a-shelf-for-everyone"), TEXT("RETAIL_PARTIAL_CREDIT"), TEXT("RETAIL_FULL_RECOUNT"), 36000, 160,
		EF::Merchants, 25, EF::Citizens, 15, EF::Regulators, 30, EF::Courts, 10);
	AddChapter(TEXT("retail-03-a-market-that-remembers"), TEXT("Retail"), TEXT("The Long Shelf"), EC::Business, 3,
		TEXT("A Market That Remembers"), TEXT("Naomi Park"), TEXT("Market Front Counter"),
		TEXT("Publish a weekly basket, fulfill reservations, and reconcile the sales ledger."),
		TEXT("Match one advertised staple price"), TEXT("Offer a broader cooperative basket"),
		TEXT("Price match drives foot traffic; co-op basket builds repeat loyalty."),
		TEXT("retail-02-the-missing-pallet"), TEXT("RETAIL_PRICE_MATCH"), TEXT("RETAIL_COOP_BASKET"), 54000, 230,
		EF::Merchants, 35, EF::Press, 15, EF::Citizens, 45, EF::TownHall, 20);

	// ---- 13. SYNTHESIS LAB (The Color of Tomorrow) ----
	AddChapter(TEXT("synthesis_lab-01-a-patent-in-pencil"), TEXT("SynthesisLab"), TEXT("The Color of Tomorrow"), EC::Business, 1,
		TEXT("A Patent in Pencil"), TEXT("Beck Rowan"), TEXT("County Materials Studio"),
		TEXT("Verify abstract input tokens, assign prototype rights, and submit a sample contract."),
		TEXT("Keep the design co-owned locally"), TEXT("License to one maker for a fixed term"),
		TEXT("Co-ownership builds local skill; term license funds equipment."),
		NAME_None, TEXT("SYNTH_COOWNED"), TEXT("SYNTH_TERM_LICENSE"), 46000, 145,
		EF::Citizens, 35, EF::TownHall, 15, EF::Merchants, 40, EF::Regulators, 10);
	AddChapter(TEXT("synthesis_lab-02-the-wrong-label"), TEXT("SynthesisLab"), TEXT("The Color of Tomorrow"), EC::Business, 2,
		TEXT("The Wrong Label"), TEXT("Beck Rowan"), TEXT("Studio Inventory Room"),
		TEXT("Quarantine the crate, request a corrected manifest, and use verified stock."),
		TEXT("Reschedule the demo event"), TEXT("Demonstrate existing verified prototype"),
		TEXT("Rescheduling gives full demo; existing prototype holds the date."),
		TEXT("synthesis_lab-01-a-patent-in-pencil"), TEXT("SYNTH_RESCHEDULED"), TEXT("SYNTH_VERIFIED_DEMO"), 52000, 180,
		EF::Regulators, 35, EF::Courts, 10, EF::Press, 25, EF::Merchants, 25);
	AddChapter(TEXT("synthesis_lab-03-a-studio-that-stays"), TEXT("SynthesisLab"), TEXT("The Color of Tomorrow"), EC::Business, 3,
		TEXT("A Studio That Stays"), TEXT("Beck Rowan"), TEXT("Studio Gallery"),
		TEXT("Close the order, publish license terms, and fund the next research cycle."),
		TEXT("Accept time-limited exclusive license"), TEXT("Sign non-exclusive local agreement"),
		TEXT("Exclusivity brings more funding; open deal spreads local access."),
		TEXT("synthesis_lab-02-the-wrong-label"), TEXT("SYNTH_EXCLUSIVE"), TEXT("SYNTH_OPEN_LOCAL"), 76000, 265,
		EF::Merchants, 45, EF::TownHall, 10, EF::Citizens, 40, EF::Press, 25);

	// ---- 14. CAFE (Roast & Ledger) ----
	AddChapter(TEXT("cafe-01-first-pour"), TEXT("Cafe"), TEXT("Roast & Ledger"), EC::Business, 1,
		TEXT("First Pour"), TEXT("Nadia Cruz"), TEXT("Morning Bell Roastery & Cafe"),
		TEXT("Dial in the espresso bar, stock fresh milk and beans, and open the sidewalk window."),
		TEXT("Offer low-cost commuter drip special"), TEXT("Focus on single-origin pour-over flight"),
		TEXT("Commuter special builds volume; pour-over builds specialty brand."),
		NAME_None, TEXT("CAFE_COMMUTER_DRIP"), TEXT("CAFE_POUROVER_BRAND"), 22000, 115,
		EF::Citizens, 40, EF::Merchants, 10, EF::Press, 25, EF::Merchants, 25);
	AddChapter(TEXT("cafe-02-bean-shortage"), TEXT("Cafe"), TEXT("Roast & Ledger"), EC::Business, 2,
		TEXT("The Bean Shortage"), TEXT("Nadia Cruz"), TEXT("Morning Bell Supply Closet"),
		TEXT("Reconcile the late wholesale shipment and keep regulars informed without overpricing."),
		TEXT("Source temporary local co-op blend"), TEXT("Trim menu to espresso classics until restock"),
		TEXT("Co-op blend supports regional growers; trimmed menu protects quality."),
		TEXT("cafe-01-first-pour"), TEXT("CAFE_COOP_BLEND"), TEXT("CAFE_TRIMMED_MENU"), 29000, 145,
		EF::Merchants, 30, EF::Citizens, 25, EF::Regulators, 15, EF::Citizens, 20);
	AddChapter(TEXT("cafe-03-late-night-openmic"), TEXT("Cafe"), TEXT("Roast & Ledger"), EC::Business, 3,
		TEXT("Late Night Open Mic"), TEXT("Nadia Cruz"), TEXT("Morning Bell Lounge"),
		TEXT("Permit evening acoustic hours, balance noise rules, and host the neighborhood showcase."),
		TEXT("Host family-friendly early acoustic set"), TEXT("Run late-night jazz & poetry series"),
		TEXT("Early set keeps neighbors calm; late series energizes downtown."),
		TEXT("cafe-02-bean-shortage"), TEXT("CAFE_EARLY_ACOUSTIC"), TEXT("CAFE_LATENIGHT_JAZZ"), 42000, 205,
		EF::Citizens, 35, EF::TownHall, 25, EF::Press, 40, EF::Underworld, 10);

	// ---- 15. BANK (Promises on Paper) ----
	AddChapter(TEXT("bank-01-the-first-loan-review"), TEXT("Bank"), TEXT("Promises on Paper"), EC::CivicAgency, 1,
		TEXT("The First Loan Review"), TEXT("Avery Shah"), TEXT("County Community Bank"),
		TEXT("Review authorized records and issue an offer with clear rate and repayment dates."),
		TEXT("Approve a smaller conservative loan"), TEXT("Require a co-funded borrower deposit"),
		TEXT("Smaller loan cuts exposure; deposit protects bank reserves."),
		NAME_None, TEXT("BANK_SMALL_LOAN"), TEXT("BANK_COFUND_DEPOSIT"), 48000, 150,
		EF::Regulators, 30, EF::Merchants, 15, EF::Merchants, 25, EF::Regulators, 25);
	AddChapter(TEXT("bank-02-a-payment-missed"), TEXT("Bank"), TEXT("Promises on Paper"), EC::CivicAgency, 2,
		TEXT("A Payment Missed"), TEXT("Avery Shah"), TEXT("Bank Service Desk"),
		TEXT("Check account status, contact owners, and offer the published hardship choices."),
		TEXT("Extend one payment date"), TEXT("Restructure three upcoming payments"),
		TEXT("Extension is simple; restructuring spreads borrower impact."),
		TEXT("bank-01-the-first-loan-review"), TEXT("BANK_EXTEND_ONE"), TEXT("BANK_RESTRUCTURE_THREE"), 54000, 190,
		EF::Citizens, 35, EF::TownHall, 10, EF::Regulators, 30, EF::Merchants, 25);
	AddChapter(TEXT("bank-03-a-bank-that-stays-open"), TEXT("Bank"), TEXT("Promises on Paper"), EC::CivicAgency, 3,
		TEXT("A Bank That Stays Open"), TEXT("Avery Shah"), TEXT("Bank Board Room"),
		TEXT("Close loan reviews, reconcile reserves, and record a board decision."),
		TEXT("Open a small neighborhood service desk"), TEXT("Fund an emergency liquidity reserve"),
		TEXT("Desk improves access; reserve sustains lending in downturns."),
		TEXT("bank-02-a-payment-missed"), TEXT("BANK_SERVICE_DESK"), TEXT("BANK_LIQUIDITY_RESERVE"), 78000, 270,
		EF::Citizens, 40, EF::Press, 20, EF::Regulators, 45, EF::TownHall, 20);

	// ---- 16. COURT (The Fair Hearing) ----
	AddChapter(TEXT("court-01-the-tenant-s-appeal"), TEXT("Court"), TEXT("The Fair Hearing"), EC::CivicAgency, 1,
		TEXT("The Tenant's Appeal"), TEXT("Judge Helena Ward"), TEXT("County Courthouse Hearing Room"),
		TEXT("Verify dates, collect permitted records, and schedule both parties fairly."),
		TEXT("Request missing record before hearing"), TEXT("Proceed with uncertainty formally disclosed"),
		TEXT("Request clarifies timeline; proceeding avoids undue delay."),
		NAME_None, TEXT("COURT_REQUEST_RECORD"), TEXT("COURT_PROCEED_DISCLOSED"), 44000, 150,
		EF::Courts, 35, EF::Regulators, 20, EF::Citizens, 25, EF::Courts, 20);
	AddChapter(TEXT("court-02-the-fine-reversed"), TEXT("Court"), TEXT("The Fair Hearing"), EC::CivicAgency, 2,
		TEXT("The Fine Reversed"), TEXT("Judge Helena Ward"), TEXT("Courthouse Records Desk"),
		TEXT("Check the parcel, receive any correction, and issue a written appealable ruling."),
		TEXT("Dismiss the mismatch outright"), TEXT("Return for corrected notice within window"),
		TEXT("Dismissal ends matter; correction restarts clean response window."),
		TEXT("court-01-the-tenant-s-appeal"), TEXT("COURT_DISMISSED"), TEXT("COURT_CORRECTED_NOTICE"), 52000, 185,
		EF::Citizens, 40, EF::Courts, 20, EF::Regulators, 35, EF::Courts, 20);
	AddChapter(TEXT("court-03-the-record-sealed"), TEXT("Court"), TEXT("The Fair Hearing"), EC::CivicAgency, 3,
		TEXT("The Record Sealed"), TEXT("Judge Helena Ward"), TEXT("County Courthouse Hearing Room"),
		TEXT("Finalize the decision, seal or return restricted documents, and notify parties."),
		TEXT("Seal document for defined review period"), TEXT("Return document to source agency"),
		TEXT("Sealing preserves appeal; return minimizes retained personal data."),
		TEXT("court-02-the-fine-reversed"), TEXT("COURT_SEAL_REVIEW"), TEXT("COURT_RETURN_SOURCE"), 72000, 260,
		EF::Courts, 45, EF::Police, 15, EF::Citizens, 35, EF::Press, 20);

	// ---- 17. CRISIS RESPONSE (One County, One Call) ----
	AddChapter(TEXT("crisis_response-01-the-notice"), TEXT("CrisisResponse"), TEXT("One County, One Call"), EC::Scenario, 1,
		TEXT("The Notice"), TEXT("Cora Vale"), TEXT("County Emergency Desk"),
		TEXT("Acknowledge the notice, follow the responder route, and confirm reception staffing."),
		TEXT("Open the larger civic center"), TEXT("Open the faster smaller library desk"),
		TEXT("Civic center holds more; library opens sooner before transfer."),
		NAME_None, TEXT("CRISIS_CIVIC_CENTER"), TEXT("CRISIS_LIBRARY_DESK"), 40000, 155,
		EF::TownHall, 35, EF::Citizens, 25, EF::Citizens, 40, EF::Police, 20);
	AddChapter(TEXT("crisis_response-02-a-name-on-the-list"), TEXT("CrisisResponse"), TEXT("One County, One Call"), EC::Scenario, 2,
		TEXT("A Name on the List"), TEXT("Cora Vale"), TEXT("County Emergency Reception"),
		TEXT("Collect consented contact details, match claims, and log welfare checks."),
		TEXT("Use a private call-back list"), TEXT("Publish general service-times board"),
		TEXT("Call-backs protect privacy; general board informs faster."),
		TEXT("crisis_response-01-the-notice"), TEXT("CRISIS_PRIVATE_CALLBACK"), TEXT("CRISIS_PUBLIC_BOARD"), 48000, 190,
		EF::Regulators, 30, EF::Citizens, 25, EF::Press, 30, EF::Citizens, 20);
	AddChapter(TEXT("crisis_response-03-the-all-clear"), TEXT("CrisisResponse"), TEXT("One County, One Call"), EC::Scenario, 3,
		TEXT("The All-Clear"), TEXT("Cora Vale"), TEXT("County Recovery Office"),
		TEXT("Publish verified status, return supplies, and close response log with referrals."),
		TEXT("Share a short verified update now"), TEXT("Wait for the complete formal briefing"),
		TEXT("Early update cuts rumor; formal briefing is fuller."),
		TEXT("crisis_response-02-a-name-on-the-list"), TEXT("CRISIS_EARLY_UPDATE"), TEXT("CRISIS_FORMAL_BRIEFING"), 68000, 265,
		EF::Citizens, 45, EF::Press, 25, EF::TownHall, 35, EF::Regulators, 25);

	// ---- 18. FBI (Lines on a Map) ----
	AddChapter(TEXT("fbi-01-the-referral"), TEXT("FBI"), TEXT("Lines on a Map"), EC::CivicAgency, 1,
		TEXT("The Referral"), TEXT("Agent Nia Brooks"), TEXT("Regional Investigation Office"),
		TEXT("Validate the referral and request only records named in the authorization."),
		TEXT("Review records sequentially"), TEXT("Confirm shared identity key with county first"),
		TEXT("Sequential is quicker; shared key prevents false matching."),
		NAME_None, TEXT("FBI_SEQUENTIAL"), TEXT("FBI_IDENTITY_KEY"), 52000, 160,
		EF::Police, 30, EF::Regulators, 20, EF::Courts, 35, EF::Regulators, 25);
	AddChapter(TEXT("fbi-02-three-receipts"), TEXT("FBI"), TEXT("Lines on a Map"), EC::CivicAgency, 2,
		TEXT("Three Receipts"), TEXT("Agent Nia Brooks"), TEXT("County Records Annex"),
		TEXT("Compare authorized receipts, log the mismatch, and seek narrow authority if needed."),
		TEXT("Close referral as clerical error"), TEXT("Seek narrow extension for unresolved link"),
		TEXT("Closing avoids excess access; extension resolves mystery."),
		TEXT("fbi-01-the-referral"), TEXT("FBI_CLOSE_CLERICAL"), TEXT("FBI_NARROW_EXTENSION"), 60000, 195,
		EF::Citizens, 30, EF::Courts, 20, EF::Police, 35, EF::Underworld, -30);
	AddChapter(TEXT("fbi-03-a-shared-finding"), TEXT("FBI"), TEXT("Lines on a Map"), EC::CivicAgency, 3,
		TEXT("A Shared Finding"), TEXT("Agent Nia Brooks"), TEXT("Regional Investigation Office"),
		TEXT("Submit sourced finding, return duplicates, and document the correction path."),
		TEXT("Publish a joint federal-county correction"), TEXT("Let the county agency issue its own update"),
		TEXT("Joint notice aligns facts; local update preserves county ownership."),
		TEXT("fbi-02-three-receipts"), TEXT("FBI_JOINT_NOTICE"), TEXT("FBI_LOCAL_UPDATE"), 85000, 290,
		EF::Regulators, 40, EF::Press, 25, EF::TownHall, 45, EF::Police, 20);

	// ---- 19. FREIGHT (On the Manifest) ----
	AddChapter(TEXT("freight-01-first-route-out"), TEXT("Freight"), TEXT("On the Manifest"), EC::CivicAgency, 1,
		TEXT("First Route Out"), TEXT("Milo Grant"), TEXT("County Freight Yard"),
		TEXT("Review manifests, confirm capacity, and publish realistic arrival windows."),
		TEXT("Prioritize perishable commercial goods"), TEXT("Prioritize time-sensitive public supplies"),
		TEXT("Protects one critical chain while rebooking the other."),
		NAME_None, TEXT("FREIGHT_PERISHABLES"), TEXT("FREIGHT_PUBLIC_SUPPLIES"), 38000, 140,
		EF::Merchants, 40, EF::Citizens, 10, EF::TownHall, 35, EF::Citizens, 25);
	AddChapter(TEXT("freight-02-a-seal-that-does-not-match"), TEXT("Freight"), TEXT("On the Manifest"), EC::CivicAgency, 2,
		TEXT("A Seal That Does Not Match"), TEXT("Milo Grant"), TEXT("Depot Transfer Bay"),
		TEXT("Compare signed manifests, record discrepancy, and call supervisor verification."),
		TEXT("Hold load on bay for full recount"), TEXT("Transfer to secure storage under joint exception"),
		TEXT("Recount delays service; secure storage preserves custody."),
		TEXT("freight-01-first-route-out"), TEXT("FREIGHT_RECOUNT"), TEXT("FREIGHT_SECURE_STORAGE"), 48000, 180,
		EF::Regulators, 35, EF::Police, 15, EF::Merchants, 30, EF::Courts, 15);
	AddChapter(TEXT("freight-03-routes-worth-keeping"), TEXT("Freight"), TEXT("On the Manifest"), EC::CivicAgency, 3,
		TEXT("Routes Worth Keeping"), TEXT("Milo Grant"), TEXT("County Freight Yard"),
		TEXT("Reconcile fees, post route cut-offs, and close month without custody exceptions."),
		TEXT("Buy a second dedicated delivery van"), TEXT("Contract spare capacity from partner"),
		TEXT("Second van gives independence; contract keeps flexibility."),
		TEXT("freight-02-a-seal-that-does-not-match"), TEXT("FREIGHT_SECOND_VAN"), TEXT("FREIGHT_CONTRACT_CAP"), 66000, 250,
		EF::Merchants, 45, EF::TownHall, 15, EF::Merchants, 25, EF::Regulators, 25);

	// ---- 20. IRS (Every Receipt) ----
	AddChapter(TEXT("irs-01-a-return-with-a-question"), TEXT("IRS"), TEXT("Every Receipt"), EC::CivicAgency, 1,
		TEXT("A Return With a Question"), TEXT("Examiner Cora Wynn"), TEXT("County Revenue Office"),
		TEXT("Verify period, compare permitted records, and issue a clear calculation notice."),
		TEXT("Ask for voluntary correction"), TEXT("Open formal review with fixed response window"),
		TEXT("Voluntary is collaborative; formal notice enforces appeal dates."),
		NAME_None, TEXT("IRS_VOLUNTARY"), TEXT("IRS_FORMAL_REVIEW"), 46000, 150,
		EF::Merchants, 30, EF::Regulators, 15, EF::Regulators, 40, EF::Courts, 10);
	AddChapter(TEXT("irs-02-the-amended-ledger"), TEXT("IRS"), TEXT("Every Receipt"), EC::CivicAgency, 2,
		TEXT("The Amended Ledger"), TEXT("Examiner Cora Wynn"), TEXT("Revenue Office Interview Room"),
		TEXT("Reconcile amended return, remove duplicate assessment, and log open question."),
		TEXT("Close the review promptly"), TEXT("Request one additional authorized statement"),
		TEXT("Closing honors correction; extra statement settles lingering doubt."),
		TEXT("irs-01-a-return-with-a-question"), TEXT("IRS_CLOSE_PROMPT"), TEXT("IRS_EXTRA_STATEMENT"), 54000, 185,
		EF::Citizens, 35, EF::Merchants, 20, EF::Regulators, 35, EF::Courts, 20);
	AddChapter(TEXT("irs-03-a-fair-close"), TEXT("IRS"), TEXT("Every Receipt"), EC::CivicAgency, 3,
		TEXT("A Fair Close"), TEXT("Examiner Cora Wynn"), TEXT("Revenue Review Desk"),
		TEXT("Submit finding, issue final statement, and retain only required records."),
		TEXT("Provide a plain-language phone call"), TEXT("Issue a written final determination notice"),
		TEXT("Call answers questions immediately; written notice is durable."),
		TEXT("irs-02-the-amended-ledger"), TEXT("IRS_PLAIN_CALL"), TEXT("IRS_WRITTEN_FINAL"), 70000, 255,
		EF::Citizens, 40, EF::Press, 15, EF::Courts, 35, EF::Regulators, 30);

	// ---- 21. MAYOR (The Seat at the Table) ----
	AddChapter(TEXT("mayor-01-the-open-agenda"), TEXT("Mayor"), TEXT("The Seat at the Table"), EC::CivicAgency, 1,
		TEXT("The Open Agenda"), TEXT("Maya Chen"), TEXT("County Hall Chamber"),
		TEXT("Post the agenda, attach estimates, and schedule a public listening session."),
		TEXT("Study the road and clinic first"), TEXT("Include a small downtown plaza pilot"),
		TEXT("Essential services get priority or plaza pilot tests public appetite."),
		NAME_None, TEXT("MAYOR_ROADS_CLINIC"), TEXT("MAYOR_PLAZA_PILOT"), 44000, 150,
		EF::TownHall, 35, EF::Regulators, 15, EF::Citizens, 40, EF::Press, 20);
	AddChapter(TEXT("mayor-02-the-promise-register"), TEXT("Mayor"), TEXT("The Seat at the Table"), EC::CivicAgency, 2,
		TEXT("The Promise Register"), TEXT("Maya Chen"), TEXT("County Hall Budget Office"),
		TEXT("Reconcile promises with budget lines, publish status, and assign owners."),
		TEXT("Fund one complete flagship project"), TEXT("Split budget across two pilot studies"),
		TEXT("One project finishes completely; two pilots build early evidence."),
		TEXT("mayor-01-the-open-agenda"), TEXT("MAYOR_ONE_FLAGSHIP"), TEXT("MAYOR_TWO_PILOTS"), 56000, 190,
		EF::Citizens, 35, EF::TownHall, 25, EF::Merchants, 30, EF::Press, 25);
	AddChapter(TEXT("mayor-03-a-county-that-reports-back"), TEXT("Mayor"), TEXT("The Seat at the Table"), EC::CivicAgency, 3,
		TEXT("A County That Reports Back"), TEXT("Maya Chen"), TEXT("County Hall Public Gallery"),
		TEXT("Verify milestone, update public dashboard, and record vote on timeline."),
		TEXT("Accept extension with fresh inspection"), TEXT("Rescope for partial opening on schedule"),
		TEXT("Extension preserves scope; partial opening serves residents sooner."),
		TEXT("mayor-02-the-promise-register"), TEXT("MAYOR_EXTEND_INSPECT"), TEXT("MAYOR_PARTIAL_OPEN"), 80000, 280,
		EF::Regulators, 40, EF::TownHall, 30, EF::Citizens, 45, EF::Press, 25);

	// ---- 22. POLICE (A Quiet Shift) ----
	AddChapter(TEXT("police-01-roll-call"), TEXT("Police"), TEXT("A Quiet Shift"), EC::CivicAgency, 1,
		TEXT("Roll Call"), TEXT("Officer Sam Ortega"), TEXT("County Police Station"),
		TEXT("Accept the call, verify jurisdiction, and record only observable facts."),
		TEXT("Respond immediately in person"), TEXT("Request nearby NPC backup coverage"),
		TEXT("Immediate response cuts wait; coverage protects both active calls."),
		NAME_None, TEXT("POLICE_IMMEDIATE"), TEXT("POLICE_COORDINATED"), 38000, 140,
		EF::Citizens, 35, EF::Police, 20, EF::Police, 40, EF::Regulators, 10);
	AddChapter(TEXT("police-02-the-shop-report"), TEXT("Police"), TEXT("A Quiet Shift"), EC::CivicAgency, 2,
		TEXT("The Shop Report"), TEXT("Officer Sam Ortega"), TEXT("Maple Street Market"),
		TEXT("Record report, verify safety, and route payment dispute to civil desk."),
		TEXT("Offer voluntary information exchange"), TEXT("Issue formal referral and case number"),
		TEXT("Exchange resolves confusion fast; referral preserves neutrality."),
		TEXT("police-01-roll-call"), TEXT("POLICE_VOLUNTARY_EXCH"), TEXT("POLICE_FORMAL_REFERRAL"), 46000, 175,
		EF::Merchants, 30, EF::Citizens, 20, EF::Courts, 35, EF::Police, 20);
	AddChapter(TEXT("police-03-a-case-that-closes"), TEXT("Police"), TEXT("A Quiet Shift"), EC::CivicAgency, 3,
		TEXT("A Case That Closes"), TEXT("Officer Sam Ortega"), TEXT("Police Review Room"),
		TEXT("Submit report, correct only from source, and finish supervisor review."),
		TEXT("Return report for sourced correction"), TEXT("Close with uncertainty transparently stated"),
		TEXT("Correction settles gaps; transparent close avoids guessing."),
		TEXT("police-02-the-shop-report"), TEXT("POLICE_CORRECTED"), TEXT("POLICE_TRANSPARENT_CLOSE"), 64000, 245,
		EF::Courts, 40, EF::Police, 25, EF::Press, 30, EF::Citizens, 30);

	// ---- 23. REPAIR (Keep the County Moving) ----
	AddChapter(TEXT("repair-01-the-queue-on-the-board"), TEXT("Repair"), TEXT("Keep the County Moving"), EC::Business, 1,
		TEXT("The Queue on the Board"), TEXT("Ruth Bell"), TEXT("Bell Street Repair"),
		TEXT("Inspect work orders, verify parts, and give every customer a service window."),
		TEXT("Prioritize essential county fleet vehicle"), TEXT("Honor oldest private customer job first"),
		TEXT("Fleet keeps county running; queue order builds loyal locals."),
		NAME_None, TEXT("REPAIR_FLEET_FIRST"), TEXT("REPAIR_QUEUE_ORDER"), 32000, 130,
		EF::TownHall, 30, EF::Police, 15, EF::Citizens, 40, EF::Merchants, 15);
	AddChapter(TEXT("repair-02-the-estimate-changed"), TEXT("Repair"), TEXT("Keep the County Moving"), EC::Business, 2,
		TEXT("The Estimate Changed"), TEXT("Ruth Bell"), TEXT("Bell Street Repair"),
		TEXT("Compare approvals with invoice, refund unauthorized lines, issue revised quote."),
		TEXT("Stop work pending written approval"), TEXT("Finish only the originally authorized work"),
		TEXT("Stopping protects consent; partial finish returns drivable vehicle."),
		TEXT("repair-01-the-queue-on-the-board"), TEXT("REPAIR_STOP_APPROVAL"), TEXT("REPAIR_LIMITED_FINISH"), 40000, 165,
		EF::Regulators, 30, EF::Citizens, 20, EF::Merchants, 30, EF::Citizens, 20);
	AddChapter(TEXT("repair-03-the-shop-that-answers"), TEXT("Repair"), TEXT("Keep the County Moving"), EC::Business, 3,
		TEXT("The Shop That Answers"), TEXT("Ruth Bell"), TEXT("Bell Street Repair Yard"),
		TEXT("Close open tickets, publish capacity, and fund a parts reserve."),
		TEXT("Accept limited municipal fleet contract"), TEXT("Focus on walk-ins and emergency calls"),
		TEXT("Contract stabilizes cash; walk-ins preserve flexibility."),
		TEXT("repair-02-the-estimate-changed"), TEXT("REPAIR_FLEET_CONTRACT"), TEXT("REPAIR_WALKIN_FOCUS"), 56000, 235,
		EF::TownHall, 35, EF::Merchants, 25, EF::Citizens, 40, EF::Press, 20);

	// ---- 24. RESTRICTED CROP (Green Lines) ----
	AddChapter(TEXT("restricted_crop-01-a-license-in-review"), TEXT("RestrictedCrop"), TEXT("Green Lines"), EC::Scenario, 1,
		TEXT("A License in Review"), TEXT("Beck Rowan"), TEXT("North Plot Cooperative"),
		TEXT("Pause new assignments, reconcile sealed tokens, and submit license record."),
		TEXT("Pause the whole cooperative site"), TEXT("Continue only licensed ornamental plots"),
		TEXT("Full pause is simple; narrow scope preserves compliant revenue."),
		NAME_None, TEXT("RCROP_FULL_PAUSE"), TEXT("RCROP_ORNAMENTAL_ONLY"), 38000, 145,
		EF::Regulators, 40, EF::Police, 10, EF::Merchants, 30, EF::Regulators, 15);
	AddChapter(TEXT("restricted_crop-02-the-boundary-map"), TEXT("RestrictedCrop"), TEXT("Green Lines"), EC::Scenario, 2,
		TEXT("The Boundary Map"), TEXT("Beck Rowan"), TEXT("North Plot Cooperative Office"),
		TEXT("Hold disputed lot, verify records, and ship only licensed inventory."),
		TEXT("Delay the entire outgoing order"), TEXT("Ship verified portion with split invoice"),
		TEXT("Full delay simplifies records; split shipment satisfies urgent need."),
		TEXT("restricted_crop-01-a-license-in-review"), TEXT("RCROP_DELAY_ALL"), TEXT("RCROP_SPLIT_SHIP"), 46000, 180,
		EF::Courts, 30, EF::Regulators, 20, EF::Merchants, 35, EF::Underworld, 15);
	AddChapter(TEXT("restricted_crop-03-a-vote-for-the-next-season"), TEXT("RestrictedCrop"), TEXT("Green Lines"), EC::Scenario, 3,
		TEXT("A Vote for the Next Season"), TEXT("Beck Rowan"), TEXT("North Plot Co-op Meeting Room"),
		TEXT("Close review, settle worker pay, and record a funded member vote."),
		TEXT("Reapply under revised county license"), TEXT("Convert facility to ornamental crops"),
		TEXT("Reapplication retains specialty arc; conversion gives stability."),
		TEXT("restricted_crop-02-the-boundary-map"), TEXT("RCROP_REAPPLY"), TEXT("RCROP_CONVERT_ORNAMENTAL"), 66000, 250,
		EF::Underworld, 25, EF::Press, 15, EF::TownHall, 35, EF::Regulators, 35);

	// ---- 25. RESTRICTED LAB (Glass Ledger) ----
	AddChapter(TEXT("restricted_lab-01-the-sealed-room"), TEXT("RestrictedLab"), TEXT("Glass Ledger"), EC::Scenario, 1,
		TEXT("The Sealed Room"), TEXT("Vale Mercer"), TEXT("Old Glassworks Records Office"),
		TEXT("Match sealed items to ledger IDs and transfer to approved disposal queue."),
		TEXT("Conduct a two-person full recount"), TEXT("Accept verified seal list with audit hold"),
		TEXT("Recount resolves gaps; seal list moves faster with hold."),
		NAME_None, TEXT("RLAB_TWO_PERSON_RECOUNT"), TEXT("RLAB_AUDIT_HOLD"), 50000, 160,
		EF::Regulators, 40, EF::Courts, 15, EF::Police, 25, EF::Regulators, 20);
	AddChapter(TEXT("restricted_lab-02-a-worker-at-the-gate"), TEXT("RestrictedLab"), TEXT("Glass Ledger"), EC::Scenario, 2,
		TEXT("A Worker at the Gate"), TEXT("Vale Mercer"), TEXT("Old Glassworks Visitor Lot"),
		TEXT("Verify claim via records, refer worker to support, correct public notice."),
		TEXT("Offer private records appointment"), TEXT("Publish verified closure statement first"),
		TEXT("Appointment protects privacy; statement quells rumors faster."),
		TEXT("restricted_lab-01-the-sealed-room"), TEXT("RLAB_PRIVATE_APPT"), TEXT("RLAB_PUBLIC_STATEMENT"), 58000, 195,
		EF::Citizens, 40, EF::Courts, 15, EF::Press, 40, EF::TownHall, 15);
	AddChapter(TEXT("restricted_lab-03-the-last-ledger"), TEXT("RestrictedLab"), TEXT("Glass Ledger"), EC::Scenario, 3,
		TEXT("The Last Ledger"), TEXT("Vale Mercer"), TEXT("County Records Annex"),
		TEXT("Document mismatch, request independent review, fund worker-support plan."),
		TEXT("Keep all records on short audit hold"), TEXT("Release verified employment records now"),
		TEXT("Hold preserves set; partial release helps workers immediately."),
		TEXT("restricted_lab-02-a-worker-at-the-gate"), TEXT("RLAB_FULL_HOLD"), TEXT("RLAB_PARTIAL_RELEASE"), 82000, 285,
		EF::Courts, 40, EF::Regulators, 30, EF::Citizens, 45, EF::Press, 25);

	// ---- 26. THIEF SCENARIO (The Borrowed Bell) ----
	AddChapter(TEXT("thief_scenario-01-a-game-with-permission"), TEXT("ThiefScenario"), TEXT("The Borrowed Bell"), EC::Scenario, 1,
		TEXT("A Game With Permission"), TEXT("Jordan Pike"), TEXT("County Lantern Festival"),
		TEXT("Read scenario card, accept challenge, and follow marked clues to the prop."),
		TEXT("Play solo against the festival timer"), TEXT("Team up with an NPC volunteer"),
		TEXT("Solo boosts personal score; teamwork shares reward and eases pace."),
		NAME_None, TEXT("THIEF_SOLO_RUN"), TEXT("THIEF_TEAM_RUN"), 26000, 125,
		EF::Underworld, 30, EF::Press, 15, EF::Citizens, 40, EF::TownHall, 15);
	AddChapter(TEXT("thief_scenario-02-the-honest-return"), TEXT("ThiefScenario"), TEXT("The Borrowed Bell"), EC::Scenario, 2,
		TEXT("The Honest Return"), TEXT("Jordan Pike"), TEXT("Festival Puzzle Room"),
		TEXT("Keep prop in zone, notify marshal, and log round fairly."),
		TEXT("Pause round for a marshal check"), TEXT("Restart round with clearer prop label"),
		TEXT("Pause protects record; restart keeps the round fair."),
		TEXT("thief_scenario-01-a-game-with-permission"), TEXT("THIEF_MARSHAL_CHECK"), TEXT("THIEF_CLEAN_RESTART"), 32000, 155,
		EF::Police, 30, EF::Courts, 10, EF::Citizens, 35, EF::Press, 15);
	AddChapter(TEXT("thief_scenario-03-the-final-clue"), TEXT("ThiefScenario"), TEXT("The Borrowed Bell"), EC::Scenario, 3,
		TEXT("The Final Clue"), TEXT("Jordan Pike"), TEXT("County Lantern Festival Stage"),
		TEXT("Submit verified result, return prop, and choose community reward."),
		TEXT("Keep cosmetic festival champion token"), TEXT("Donate reward to volunteer fund"),
		TEXT("Token unlocks cosmetic; donation funds future opt-in games."),
		TEXT("thief_scenario-02-the-honest-return"), TEXT("THIEF_KEEP_TOKEN"), TEXT("THIEF_DONATE_FUND"), 48000, 220,
		EF::Press, 30, EF::Underworld, 20, EF::Citizens, 50, EF::TownHall, 25);

	// ---- 27. UTILITY (Lights at Sundown) ----
	AddChapter(TEXT("utility-01-the-outage-board"), TEXT("Utility"), TEXT("Lights at Sundown"), EC::CivicAgency, 1,
		TEXT("The Outage Board"), TEXT("Mara Ellis"), TEXT("County Utility Yard"),
		TEXT("Verify reports, assign authorized crew, and publish next update time."),
		TEXT("Restore clinic and response desk first"), TEXT("Restore largest residential block first"),
		TEXT("Chosen zone powers up first; other receives clear backup plan."),
		NAME_None, TEXT("UTIL_CLINIC_FIRST"), TEXT("UTIL_RESIDENTIAL_FIRST"), 42000, 145,
		EF::TownHall, 35, EF::Police, 15, EF::Citizens, 45, EF::Press, 15);
	AddChapter(TEXT("utility-02-a-meter-that-disagrees"), TEXT("Utility"), TEXT("Lights at Sundown"), EC::CivicAgency, 2,
		TEXT("A Meter That Disagrees"), TEXT("Mara Ellis"), TEXT("Utility Service Office"),
		TEXT("Check meter history, schedule independent reading, explain or correct bill."),
		TEXT("Wait for conclusive independent reading"), TEXT("Offer provisional credit while waiting"),
		TEXT("Reading is conclusive; credit protects customer immediately."),
		TEXT("utility-01-the-outage-board"), TEXT("UTIL_INDEP_READING"), TEXT("UTIL_PROVISIONAL_CREDIT"), 48000, 180,
		EF::Regulators, 35, EF::Courts, 10, EF::Citizens, 40, EF::Merchants, 15);
	AddChapter(TEXT("utility-03-a-rate-in-public"), TEXT("Utility"), TEXT("Lights at Sundown"), EC::CivicAgency, 3,
		TEXT("A Rate in Public"), TEXT("Mara Ellis"), TEXT("County Utility Hearing Room"),
		TEXT("Publish maintenance budget, hold comment, and record dated decision."),
		TEXT("Approve small rate increase for upkeep"), TEXT("Defer expansion to freeze current rates"),
		TEXT("Increase funds maintenance; deferral preserves monthly bills."),
		TEXT("utility-02-a-meter-that-disagrees"), TEXT("UTIL_RATE_INCREASE"), TEXT("UTIL_FREEZE_RATES"), 70000, 255,
		EF::Regulators, 40, EF::TownHall, 25, EF::Citizens, 45, EF::Merchants, 25);

	// ---- 28. WHOLESALER (Empty Crates) ----
	AddChapter(TEXT("wholesaler-01-a-count-before-credit"), TEXT("Wholesaler"), TEXT("Empty Crates"), EC::CivicAgency, 1,
		TEXT("A Count Before Credit"), TEXT("Lena Cho"), TEXT("County Wholesale Depot"),
		TEXT("Match manifest, invoice, and received stock; release verified pallets only."),
		TEXT("Freeze new credit lines during review"), TEXT("Accept cash-only orders during review"),
		TEXT("Freeze trims risk; cash-only retains smaller customer pool."),
		NAME_None, TEXT("WHSL_CREDIT_FREEZE"), TEXT("WHSL_CASH_ONLY"), 40000, 140,
		EF::Regulators, 30, EF::Merchants, 10, EF::Merchants, 35, EF::Citizens, 10);
	AddChapter(TEXT("wholesaler-02-the-small-buyers"), TEXT("Wholesaler"), TEXT("Empty Crates"), EC::CivicAgency, 2,
		TEXT("The Small Buyers"), TEXT("Lena Cho"), TEXT("Wholesale Counter"),
		TEXT("Compare funded orders, reserve route capacity, and post allocation rules."),
		TEXT("Reserve shared route for local buyers"), TEXT("Accept the regional chain's volume deal"),
		TEXT("Shared route helps locals; chain stabilizes volume."),
		TEXT("wholesaler-01-a-count-before-credit"), TEXT("WHSL_LOCAL_ROUTE"), TEXT("WHSL_CHAIN_VOLUME"), 50000, 180,
		EF::Citizens, 40, EF::Merchants, 25, EF::Merchants, 40, EF::TownHall, 10);
	AddChapter(TEXT("wholesaler-03-the-depot-agreement"), TEXT("Wholesaler"), TEXT("Empty Crates"), EC::CivicAgency, 3,
		TEXT("The Depot Agreement"), TEXT("Lena Cho"), TEXT("County Wholesale Depot"),
		TEXT("Close disputed credits, settle suppliers, sign renewal or move plan."),
		TEXT("Renew lease with smaller dock upgrade"), TEXT("Relocate to lower-cost warehouse space"),
		TEXT("Renewal keeps routes; relocation reduces fixed overhead."),
		TEXT("wholesaler-02-the-small-buyers"), TEXT("WHSL_RENEW_UPGRADE"), TEXT("WHSL_RELOCATE"), 68000, 250,
		EF::Merchants, 40, EF::TownHall, 20, EF::Regulators, 25, EF::Merchants, 25);
}

// ============================================================================
// CATALOG QUERIES
// ============================================================================

int32 UCountyExtendedCampaignRuntimeSubsystem::GetCampaignCount() const
{
	return OrderedCampaignKeys.Num();
}

TArray<FName> UCountyExtendedCampaignRuntimeSubsystem::GetAllCampaignKeys() const
{
	return OrderedCampaignKeys;
}

bool UCountyExtendedCampaignRuntimeSubsystem::GetChapterDef(FName ChapterId, FCountyExtQuestChapterDef& OutDef) const
{
	if (const FCountyExtQuestChapterDef* Found = ChapterDefs.Find(ChapterId))
	{
		OutDef = *Found;
		return true;
	}
	return false;
}

TArray<FCountyExtQuestChapterDef> UCountyExtendedCampaignRuntimeSubsystem::GetChaptersForCampaign(FName CampaignKey) const
{
	TArray<FCountyExtQuestChapterDef> Result;
	for (const FName& Id : OrderedChapterIds)
	{
		if (const FCountyExtQuestChapterDef* Def = ChapterDefs.Find(Id))
		{
			if (Def->CampaignKey == CampaignKey)
			{
				Result.Add(*Def);
			}
		}
	}
	return Result;
}

// ============================================================================
// STATE MACHINE & IDEMPOTENT RECEIPTS
// ============================================================================

void UCountyExtendedCampaignRuntimeSubsystem::RefreshUnlocks()
{
	for (const FName& Id : OrderedChapterIds)
	{
		const FCountyExtQuestChapterDef* Def = ChapterDefs.Find(Id);
		FCountyExtQuestChapterState* State = ChapterStates.Find(Id);
		if (!Def || !State || State->Status != ECountyExtQuestStatus::Locked)
		{
			continue;
		}
		if (Def->PrerequisiteChapterId.IsNone())
		{
			State->Status = ECountyExtQuestStatus::Available;
			continue;
		}
		if (const FCountyExtQuestChapterState* Prereq = ChapterStates.Find(Def->PrerequisiteChapterId))
		{
			if (Prereq->Status == ECountyExtQuestStatus::Completed)
			{
				State->Status = ECountyExtQuestStatus::Available;
			}
		}
	}
}

bool UCountyExtendedCampaignRuntimeSubsystem::GetChapterState(FName ChapterId, FCountyExtQuestChapterState& OutState) const
{
	if (const FCountyExtQuestChapterState* Found = ChapterStates.Find(ChapterId))
	{
		OutState = *Found;
		return true;
	}
	return false;
}

bool UCountyExtendedCampaignRuntimeSubsystem::CanStartChapter(FName ChapterId, FString& OutReason) const
{
	const FCountyExtQuestChapterDef* Def = ChapterDefs.Find(ChapterId);
	const FCountyExtQuestChapterState* State = ChapterStates.Find(ChapterId);
	if (!Def || !State)
	{
		OutReason = TEXT("Chapter not found.");
		return false;
	}
	if (State->Status == ECountyExtQuestStatus::Completed)
	{
		OutReason = TEXT("Chapter already completed.");
		return false;
	}
	if (State->Status == ECountyExtQuestStatus::Locked)
	{
		OutReason = FString::Printf(TEXT("Requires prerequisite chapter: %s"), *Def->PrerequisiteChapterId.ToString());
		return false;
	}
	OutReason.Empty();
	return true;
}

bool UCountyExtendedCampaignRuntimeSubsystem::StartChapter(FName ChapterId, FString& OutError)
{
	if (!CanStartChapter(ChapterId, OutError))
	{
		return false;
	}
	FCountyExtQuestChapterState* State = ChapterStates.Find(ChapterId);
	if (State->Status == ECountyExtQuestStatus::Available)
	{
		State->Status = ECountyExtQuestStatus::Active;
		State->StartedGameDay = CurrentGameDay;
	}
	return true;
}

bool UCountyExtendedCampaignRuntimeSubsystem::AdvanceObjectiveProgress(FName ChapterId, int32 DeltaSteps)
{
	FCountyExtQuestChapterState* State = ChapterStates.Find(ChapterId);
	if (!State || State->Status != ECountyExtQuestStatus::Active || DeltaSteps <= 0)
	{
		return false;
	}
	State->ObjectiveStepsDone = FMath::Min(State->ObjectiveStepsRequired, State->ObjectiveStepsDone + DeltaSteps);
	return true;
}

FCountyExtQuestCompletionReceipt UCountyExtendedCampaignRuntimeSubsystem::CompleteChapterWithChoice(
	FName ChapterId,
	ECountyExtQuestChoice Choice,
	const FString& IdempotencyKey)
{
	FCountyExtQuestCompletionReceipt Receipt;
	Receipt.ChapterId = ChapterId;
	Receipt.Branch = Choice;

	// 1. Check idempotency key deduplication first.
	if (!IdempotencyKey.IsEmpty())
	{
		if (const FCountyExtQuestCompletionReceipt* Existing = CompletionReceipts.Find(IdempotencyKey))
		{
			Receipt = *Existing;
			Receipt.bDuplicateIdempotentHit = true;
			return Receipt;
		}
	}

	const FCountyExtQuestChapterDef* Def = ChapterDefs.Find(ChapterId);
	FCountyExtQuestChapterState* State = ChapterStates.Find(ChapterId);
	if (!Def || !State)
	{
		Receipt.ErrorMessage = TEXT("Chapter not found.");
		return Receipt;
	}
	if (Choice == ECountyExtQuestChoice::None)
	{
		Receipt.ErrorMessage = TEXT("Must select ChoiceA or ChoiceB.");
		return Receipt;
	}
	// If already completed under a different key, return its existing receipt idempotently.
	if (State->Status == ECountyExtQuestStatus::Completed)
	{
		if (const FCountyExtQuestCompletionReceipt* Existing = CompletionReceipts.Find(State->CompletionReceiptId))
		{
			Receipt = *Existing;
			Receipt.bDuplicateIdempotentHit = true;
			return Receipt;
		}
		Receipt.ErrorMessage = TEXT("Chapter already completed.");
		return Receipt;
	}
	if (State->Status == ECountyExtQuestStatus::Locked)
	{
		Receipt.ErrorMessage = TEXT("Prerequisite chapter not yet completed.");
		return Receipt;
	}

	const FName Flag = (Choice == ECountyExtQuestChoice::ChoiceA) ? Def->ChoiceAFlag : Def->ChoiceBFlag;
	const TArray<FCountyFactionRepDelta>& RepDeltas = (Choice == ECountyExtQuestChoice::ChoiceA) ? Def->ChoiceARepDeltas : Def->ChoiceBRepDeltas;

	if (!Flag.IsNone())
	{
		StoryFlags.Add(Flag);
	}
	for (const FCountyFactionRepDelta& RD : RepDeltas)
	{
		ApplyFactionRepDelta(RD.Faction, RD.Delta, ChapterId.ToString());
	}

	State->Status = ECountyExtQuestStatus::Completed;
	State->ChosenBranch = Choice;
	State->ObjectiveStepsDone = State->ObjectiveStepsRequired;
	State->CompletedGameDay = CurrentGameDay;

	TotalEarnedCashCents += Def->RewardCashCents;
	TotalEarnedXp += Def->RewardXp;

	Receipt.bSuccess = true;
	Receipt.ReceiptId = NextId(TEXT("QREC"));
	Receipt.GrantedFlag = Flag;
	Receipt.RewardCashCents = Def->RewardCashCents;
	Receipt.RewardXp = Def->RewardXp;

	State->CompletionReceiptId = Receipt.ReceiptId;
	CompletionReceipts.Add(Receipt.ReceiptId, Receipt);
	if (!IdempotencyKey.IsEmpty())
	{
		CompletionReceipts.Add(IdempotencyKey, Receipt);
	}

	RefreshUnlocks();
	return Receipt;
}

TArray<FName> UCountyExtendedCampaignRuntimeSubsystem::GetAllStoryFlags() const
{
	return StoryFlags.Array();
}

float UCountyExtendedCampaignRuntimeSubsystem::GetCampaignCompletionPercent(FName CampaignKey) const
{
	int32 Total = 0;
	int32 Completed = 0;
	for (const FName& Id : OrderedChapterIds)
	{
		const FCountyExtQuestChapterDef* Def = ChapterDefs.Find(Id);
		if (!Def || Def->CampaignKey != CampaignKey)
		{
			continue;
		}
		Total += 1;
		if (const FCountyExtQuestChapterState* State = ChapterStates.Find(Id))
		{
			if (State->Status == ECountyExtQuestStatus::Completed)
			{
				Completed += 1;
			}
		}
	}
	return Total > 0 ? (static_cast<float>(Completed) / static_cast<float>(Total)) * 100.0f : 0.0f;
}

TArray<FCountyExtQuestJournalEntry> UCountyExtendedCampaignRuntimeSubsystem::BuildJournalSummary(bool bOnlyActiveOrAvailable) const
{
	TArray<FCountyExtQuestJournalEntry> Out;
	for (const FName& Id : OrderedChapterIds)
	{
		const FCountyExtQuestChapterDef* Def = ChapterDefs.Find(Id);
		const FCountyExtQuestChapterState* State = ChapterStates.Find(Id);
		if (!Def || !State)
		{
			continue;
		}
		if (bOnlyActiveOrAvailable && State->Status != ECountyExtQuestStatus::Active && State->Status != ECountyExtQuestStatus::Available)
		{
			continue;
		}
		FCountyExtQuestJournalEntry E;
		E.ChapterId = Def->ChapterId;
		E.CampaignKey = Def->CampaignKey;
		E.Title = FString::Printf(TEXT("%s (%d/3): %s"), *Def->CampaignTitle, Def->ChapterIndex, *Def->ChapterTitle);
		E.ContactAndLocation = FString::Printf(TEXT("%s — %s"), *Def->ContactName, *Def->Location);
		E.Objective = Def->Objective;
		E.Status = State->Status;
		E.Branch = State->ChosenBranch;
		Out.Add(E);
	}
	return Out;
}

// ============================================================================
// RADIANT SIDE-CONTRACT / ODD-JOB GENERATOR (DETERMINISTIC SEED)
// ============================================================================

TArray<FString> UCountyExtendedCampaignRuntimeSubsystem::GenerateRadiantContracts(int32 Seed, int32 Count, int32 GameDay)
{
	FRandomStream Rng(Seed ^ (GameDay * 7919));
	TArray<FString> Created;

	static const TCHAR* Clients[] = {
		TEXT("Dottie Reed"), TEXT("Alex Chen"), TEXT("Owen Price"), TEXT("Naomi Park"),
		TEXT("Ruth Bell"), TEXT("Milo Grant"), TEXT("Nadia Cruz"), TEXT("Rosa Delgado")
	};
	static const TCHAR* Locations[] = {
		TEXT("Heartland Dealership Lot"), TEXT("Maple Street Market"), TEXT("Enterprise Diner"),
		TEXT("Sunset Pines Motel"), TEXT("Cedar Clinic"), TEXT("County Packaging Works"),
		TEXT("Greenvalley Farm"), TEXT("Lakefront Marina"), TEXT("Town Hall Plaza"), TEXT("Civic Warehouse")
	};

	const int32 NumClients = UE_ARRAY_COUNT(Clients);
	const int32 NumLocations = UE_ARRAY_COUNT(Locations);

	for (int32 i = 0; i < Count; ++i)
	{
		const ECountyRadiantJobType Type = static_cast<ECountyRadiantJobType>(i % 8);
		const int32 Diff = Rng.RandRange(1, 3);
		const int32 PickupIdx = Rng.RandRange(0, NumLocations - 1);
		int32 DropIdx = Rng.RandRange(0, NumLocations - 2);
		if (DropIdx >= PickupIdx) { DropIdx += 1; }

		FCountyRadiantContract C;
		C.ContractId = FString::Printf(TEXT("RAD-%d-%d-%03d"), Seed & 0xFFFF, GameDay, i + 1);
		C.JobType = Type;
		C.Status = ECountyRadiantStatus::Available;
		C.ClientName = Clients[Rng.RandRange(0, NumClients - 1)];
		C.PickupLocation = Locations[PickupIdx];
		C.DropoffLocation = Locations[DropIdx];
		C.Difficulty = Diff;
		C.PostedGameDay = GameDay;
		C.DeadlineGameDay = GameDay + Rng.RandRange(1, 4);
		C.PayoutCents = static_cast<int64>(9000 + Diff * 7500 + Rng.RandRange(0, 4500));
		C.RewardXp = 45 + Diff * 30;

		switch (Type)
		{
		case ECountyRadiantJobType::Delivery:
			C.Title = TEXT("Express Crate Delivery");
			C.RewardFaction = ECountyFactionId::Merchants;
			break;
		case ECountyRadiantJobType::Repair:
			C.Title = TEXT("On-Site Equipment Repair");
			C.RewardFaction = ECountyFactionId::Citizens;
			break;
		case ECountyRadiantJobType::Towing:
			C.Title = TEXT("Roadside Flatbed Tow");
			C.RewardFaction = ECountyFactionId::Police;
			break;
		case ECountyRadiantJobType::Appraisal:
			C.Title = TEXT("Property & Lot Appraisal");
			C.RewardFaction = ECountyFactionId::TownHall;
			break;
		case ECountyRadiantJobType::MysteryShopper:
			C.Title = TEXT("Mystery Shopper Audit");
			C.RewardFaction = ECountyFactionId::Regulators;
			break;
		case ECountyRadiantJobType::Catering:
			C.Title = TEXT("Civic Meeting Catering Run");
			C.RewardFaction = ECountyFactionId::Citizens;
			break;
		case ECountyRadiantJobType::Harvest:
			C.Title = TEXT("Seasonal Harvest Assist");
			C.RewardFaction = ECountyFactionId::Merchants;
			break;
		case ECountyRadiantJobType::Courier:
			C.Title = TEXT("Sealed Legal Courier");
			C.RewardFaction = ECountyFactionId::Courts;
			break;
		}
		C.FactionRepReward = 12 + Diff * 8;

		RadiantContracts.Add(C.ContractId, C);
		Created.Add(C.ContractId);
	}
	return Created;
}

bool UCountyExtendedCampaignRuntimeSubsystem::GetRadiantContract(const FString& ContractId, FCountyRadiantContract& OutContract) const
{
	if (const FCountyRadiantContract* Found = RadiantContracts.Find(ContractId))
	{
		OutContract = *Found;
		return true;
	}
	return false;
}

TArray<FCountyRadiantContract> UCountyExtendedCampaignRuntimeSubsystem::GetAvailableRadiantContracts() const
{
	TArray<FCountyRadiantContract> Out;
	for (const auto& Pair : RadiantContracts)
	{
		if (Pair.Value.Status == ECountyRadiantStatus::Available)
		{
			Out.Add(Pair.Value);
		}
	}
	return Out;
}

bool UCountyExtendedCampaignRuntimeSubsystem::AcceptRadiantContract(const FString& ContractId, FString& OutError)
{
	FCountyRadiantContract* C = RadiantContracts.Find(ContractId);
	if (!C || C->Status != ECountyRadiantStatus::Available)
	{
		OutError = TEXT("Radiant contract unavailable.");
		return false;
	}
	C->Status = ECountyRadiantStatus::Active;
	return true;
}

bool UCountyExtendedCampaignRuntimeSubsystem::CompleteRadiantContract(
	const FString& ContractId,
	const FString& IdempotencyKey,
	int64& OutPaidCents,
	FString& OutError)
{
	OutPaidCents = 0;
	if (!IdempotencyKey.IsEmpty())
	{
		if (const int64* PrevPaid = RadiantSettlementReceipts.Find(IdempotencyKey))
		{
			OutPaidCents = *PrevPaid;
			return true;
		}
	}

	FCountyRadiantContract* C = RadiantContracts.Find(ContractId);
	if (!C)
	{
		OutError = TEXT("Radiant contract not found.");
		return false;
	}
	if (C->Status == ECountyRadiantStatus::Completed)
	{
		OutPaidCents = C->PayoutCents;
		return true;
	}
	if (C->Status == ECountyRadiantStatus::Expired || C->Status == ECountyRadiantStatus::Failed)
	{
		OutError = TEXT("Radiant contract expired or failed.");
		return false;
	}

	C->Status = ECountyRadiantStatus::Completed;
	C->SettlementReceiptId = NextId(TEXT("RREC"));
	TotalEarnedCashCents += C->PayoutCents;
	TotalEarnedXp += C->RewardXp;
	ApplyFactionRepDelta(C->RewardFaction, C->FactionRepReward, ContractId);

	OutPaidCents = C->PayoutCents;
	if (!IdempotencyKey.IsEmpty())
	{
		RadiantSettlementReceipts.Add(IdempotencyKey, C->PayoutCents);
	}
	return true;
}

int32 UCountyExtendedCampaignRuntimeSubsystem::ExpireOverdueRadiantContracts(int32 GameDay)
{
	int32 ExpiredCount = 0;
	for (auto& Pair : RadiantContracts)
	{
		FCountyRadiantContract& C = Pair.Value;
		if ((C.Status == ECountyRadiantStatus::Available || C.Status == ECountyRadiantStatus::Active) && GameDay > C.DeadlineGameDay)
		{
			C.Status = ECountyRadiantStatus::Expired;
			ExpiredCount += 1;
		}
	}
	return ExpiredCount;
}
