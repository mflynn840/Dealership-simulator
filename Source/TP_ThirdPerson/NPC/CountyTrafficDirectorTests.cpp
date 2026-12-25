// Copyright Epic Games, Inc. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "NPC/CountyTrafficDirectorSubsystem.h"
#include "NPC/CountyWildlifeAndSeasons.h"

#include "Misc/AutomationTest.h"

// ============================================================================
// Traffic Director Automation Tests
// ============================================================================

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyTrafficIDMBrakingTest,
	"EnterpriseCounty.Wave6.Traffic.IDMBrakingAndStopping",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyTrafficIDMBrakingTest::RunTest(const FString& Parameters)
{
	(void)Parameters;

	// Free-road acceleration should be strongly positive when moving below desired speed.
	FCountyIDMParameters FreeRoad;
	FreeRoad.DesiredSpeedMps = 18.0f;
	FreeRoad.CurrentSpeedMps = 6.0f;
	FreeRoad.bHasLeadObstacle = false;
	const float FreeAccel = UCountyTrafficDirectorSubsystem::ComputeIDMAcceleration(FreeRoad);
	TestTrue(TEXT("Free-road IDM accelerates toward desired speed"), FreeAccel > 1.0f);

	// Following a stopped vehicle inside safe gap must brake hard.
	FCountyIDMParameters Closing;
	Closing.DesiredSpeedMps = 16.0f;
	Closing.CurrentSpeedMps = 14.0f;
	Closing.LeadGapMeters = 5.0f;
	Closing.LeadSpeedMps = 0.0f;
	Closing.bHasLeadObstacle = true;
	const float BrakeAccel = UCountyTrafficDirectorSubsystem::ComputeIDMAcceleration(Closing);
	TestTrue(TEXT("IDM commands strong braking when closing on stopped obstacle"), BrakeAccel < -4.0f);

	// Zero or negative gap must clamp to maximum braking.
	FCountyIDMParameters Overlap = Closing;
	Overlap.LeadGapMeters = 0.0f;
	const float EmergencyBrake = UCountyTrafficDirectorSubsystem::ComputeIDMAcceleration(Overlap);
	TestEqual(TEXT("Zero gap clamps to -MaxBrakingMps2"), EmergencyBrake, -Overlap.MaxBrakingMps2, 0.01f);

	// Wet/icy stopping distance must strictly exceed dry stopping distance.
	const float DryStopM = UCountyTrafficDirectorSubsystem::ComputeSafeStoppingDistance(20.0f, 1.0f, 7.5f, 1.0f);
	const float WetStopM = UCountyTrafficDirectorSubsystem::ComputeSafeStoppingDistance(20.0f, 1.0f, 7.5f, 0.65f);
	const float IceStopM = UCountyTrafficDirectorSubsystem::ComputeSafeStoppingDistance(20.0f, 1.0f, 7.5f, 0.30f);
	TestTrue(TEXT("Wet stopping distance exceeds dry"), WetStopM > DryStopM);
	TestTrue(TEXT("Ice stopping distance exceeds wet"), IceStopM > WetStopM);

	// School zone enforcement slows speed during bell windows on school days only.
	const float SchoolBellLimit = UCountyTrafficDirectorSubsystem::ComputeEffectiveSpeedLimitKmh(50.0f, ECountyRoadZoneType::SchoolZone, 8.0f, 1.0f, true);
	const float SchoolMiddayLimit = UCountyTrafficDirectorSubsystem::ComputeEffectiveSpeedLimitKmh(50.0f, ECountyRoadZoneType::SchoolZone, 12.0f, 1.0f, true);
	const float WeekendSchoolLimit = UCountyTrafficDirectorSubsystem::ComputeEffectiveSpeedLimitKmh(50.0f, ECountyRoadZoneType::SchoolZone, 8.0f, 1.0f, false);
	TestTrue(TEXT("School zone slows traffic during morning bell"), SchoolBellLimit <= 32.1f);
	TestEqual(TEXT("School zone restores posted speed outside bell window"), SchoolMiddayLimit, 50.0f, 0.01f);
	TestEqual(TEXT("School zone inactive on non-school days"), WeekendSchoolLimit, 50.0f, 0.01f);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyTrafficLaneChangeTest,
	"EnterpriseCounty.Wave6.Traffic.LaneChangeGapAcceptance",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyTrafficLaneChangeTest::RunTest(const FString& Parameters)
{
	(void)Parameters;

	const FCountyTrafficArchetypeSpec SedanSpec = UCountyTrafficDirectorSubsystem::GetArchetypeSpec(ECountyTrafficVehicleArchetype::Sedan);

	FCountyLaneChangeRequest GoodMerge;
	GoodMerge.AgentId = 1;
	GoodMerge.FromLaneId = 10;
	GoodMerge.ToLaneId = 11;
	GoodMerge.CurrentSpeedMps = 13.0f;
	GoodMerge.CurrentLaneLeadGapMeters = 10.0f;
	GoodMerge.CurrentLaneLeadSpeedMps = 7.0f;
	GoodMerge.TargetLeadGapMeters = 60.0f;
	GoodMerge.TargetLeadSpeedMps = 18.0f;
	GoodMerge.TargetLagGapMeters = 45.0f;
	GoodMerge.TargetLagSpeedMps = 12.0f;
	GoodMerge.Urgency = 0.25f;

	const FCountyLaneChangeResult GoodRes = UCountyTrafficDirectorSubsystem::EvaluateLaneChangeGap(GoodMerge, SedanSpec);
	TestTrue(TEXT("Open faster target lane accepts safe overtake"), GoodRes.bSafeToChange);
	TestTrue(TEXT("Accepted overtake provides positive acceleration advantage"), GoodRes.AccelerationAdvantageMps2 > 0.35f);

	FCountyLaneChangeRequest TightLag = GoodMerge;
	TightLag.TargetLagGapMeters = 4.0f;
	TightLag.TargetLagSpeedMps = 22.0f;
	const FCountyLaneChangeResult TightRes = UCountyTrafficDirectorSubsystem::EvaluateLaneChangeGap(TightLag, SedanSpec);
	TestFalse(TEXT("Insufficient lag gap rejects unsafe cut-in"), TightRes.bSafeToChange);

	FCountyLaneChangeRequest TightLead = GoodMerge;
	TightLead.TargetLeadGapMeters = 3.0f;
	const FCountyLaneChangeResult TightLeadRes = UCountyTrafficDirectorSubsystem::EvaluateLaneChangeGap(TightLead, SedanSpec);
	TestFalse(TEXT("Insufficient lead gap rejects merge"), TightLeadRes.bSafeToChange);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyTrafficSignalPreemptionTest,
	"EnterpriseCounty.Wave6.Traffic.SignalPreemptionAndPedestrianPhase",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyTrafficSignalPreemptionTest::RunTest(const FString& Parameters)
{
	(void)Parameters;

	FCountyIntersectionState Signal;
	Signal.IntersectionId = 7;
	Signal.ControlType = ECountySignalControlType::ActuatedLight;
	Signal.CurrentPhase = ECountySignalPhase::NorthSouthGreen;
	Signal.PhaseDurationSeconds = 22.0f;
	Signal.PedestrianRequests.Init(false, 4);
	Signal.ApproachDetectorCounts.Init(0, 4);
	Signal.LeftTurnDetectorCounts.Init(0, 4);

	// Preempt East/West while North/South is green: must transition safely through Yellow -> AllRed -> PreemptEW.
	const bool bRequested = UCountyTrafficDirectorSubsystem::ApplyEmergencyPreemption(Signal, 1, 99, 18.0f);
	TestTrue(TEXT("Emergency preemption request accepted"), bRequested);
	TestEqual(TEXT("Cross-axis preemption enters N/S yellow first (no snap to green)"), Signal.CurrentPhase, ECountySignalPhase::NorthSouthYellow);
	TestEqual(TEXT("Cross-traffic remains Red during N/S yellow"), UCountyTrafficDirectorSubsystem::QuerySignalAspectForApproach(Signal, 1, false), ECountySignalAspect::Red);

	UCountyTrafficDirectorSubsystem::AdvanceSignalController(Signal, 4.0f, 4.0f);
	TestEqual(TEXT("Next phase is all-red safety clearance"), Signal.CurrentPhase, ECountySignalPhase::AllRedAfterNS);

	UCountyTrafficDirectorSubsystem::AdvanceSignalController(Signal, 2.0f, 6.0f);
	TestEqual(TEXT("After all-red clearance signal grants E/W emergency preemption"), Signal.CurrentPhase, ECountySignalPhase::EmergencyPreemptEW);
	TestEqual(TEXT("East approach shows Green during E/W preemption"), UCountyTrafficDirectorSubsystem::QuerySignalAspectForApproach(Signal, 1, false), ECountySignalAspect::Green);
	TestEqual(TEXT("North approach shows Red during E/W preemption"), UCountyTrafficDirectorSubsystem::QuerySignalAspectForApproach(Signal, 0, false), ECountySignalAspect::Red);

	// Advance past preemption hold so signal returns safely to yellow.
	UCountyTrafficDirectorSubsystem::AdvanceSignalController(Signal, 20.0f, 26.0f);
	TestFalse(TEXT("Preemption clears automatically after hold duration"), Signal.bEmergencyPreemptionActive);
	TestEqual(TEXT("Post-preemption exits via E/W yellow"), Signal.CurrentPhase, ECountySignalPhase::EastWestYellow);

	// Request pedestrian crossing and verify scramble triggers after all-red clearance.
	Signal.PedestrianRequests[0] = true;
	UCountyTrafficDirectorSubsystem::AdvanceSignalController(Signal, 4.0f, 30.0f);
	UCountyTrafficDirectorSubsystem::AdvanceSignalController(Signal, 2.0f, 32.0f);
	UCountyTrafficDirectorSubsystem::AdvanceSignalController(Signal, 9.0f, 41.0f);
	UCountyTrafficDirectorSubsystem::AdvanceSignalController(Signal, 4.0f, 45.0f);
	// Force next NS all-red transition check cleanly.
	Signal.CurrentPhase = ECountySignalPhase::AllRedAfterNS;
	Signal.PhaseElapsedSeconds = 2.0f;
	Signal.PhaseDurationSeconds = 1.5f;
	Signal.PedestrianRequests[2] = true;
	UCountyTrafficDirectorSubsystem::AdvanceSignalController(Signal, 0.5f, 45.5f);
	TestEqual(TEXT("Pedestrian request triggers PedestrianScramble phase"), Signal.CurrentPhase, ECountySignalPhase::PedestrianScramble);
	TestEqual(TEXT("All approaches show Red during PedestrianScramble"), UCountyTrafficDirectorSubsystem::QuerySignalAspectForApproach(Signal, 1, false), ECountySignalAspect::Red);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyTrafficFourWayStopFIFOTest,
	"EnterpriseCounty.Wave6.Traffic.FourWayStopFIFO",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyTrafficFourWayStopFIFOTest::RunTest(const FString& Parameters)
{
	(void)Parameters;

	FCountyIntersectionState Stop;
	Stop.IntersectionId = 10;
	Stop.ControlType = ECountySignalControlType::FourWayStop;
	Stop.Timing.FourWayStopClearanceSeconds = 2.5f;

	// Enqueue vehicles out of chronological order; queue must maintain strict arrival order.
	TestTrue(TEXT("Enqueue agent 30 at t=5.0"), UCountyTrafficDirectorSubsystem::EnqueueFourWayStop(Stop, 30, 2, 5.0f, 0));
	TestTrue(TEXT("Enqueue agent 10 at t=2.0"), UCountyTrafficDirectorSubsystem::EnqueueFourWayStop(Stop, 10, 0, 2.0f, 0));
	TestTrue(TEXT("Enqueue agent 20 at t=3.5"), UCountyTrafficDirectorSubsystem::EnqueueFourWayStop(Stop, 20, 1, 3.5f, -1));
	TestFalse(TEXT("Duplicate enqueue rejected"), UCountyTrafficDirectorSubsystem::EnqueueFourWayStop(Stop, 10, 0, 6.0f, 0));

	TestEqual(TEXT("First released is earliest arrival (10)"), UCountyTrafficDirectorSubsystem::PollFourWayStopRelease(Stop), 10);
	TestEqual(TEXT("Cannot release second vehicle while clearance occupied"), UCountyTrafficDirectorSubsystem::PollFourWayStopRelease(Stop), INDEX_NONE);

	// Advance past clearance window so agent 20 releases next.
	UCountyTrafficDirectorSubsystem::AdvanceSignalController(Stop, 3.0f, 8.0f);
	TestEqual(TEXT("Second released after clearance is agent 20"), Stop.ActiveClearanceAgentId, 20);
	TestEqual(TEXT("VehiclesCleared incremented after first vehicle"), Stop.VehiclesCleared, 1);

	UCountyTrafficDirectorSubsystem::AdvanceSignalController(Stop, 3.0f, 11.0f);
	TestEqual(TEXT("Third released after clearance is agent 30"), Stop.ActiveClearanceAgentId, 30);
	TestEqual(TEXT("Queue is now empty"), Stop.FourWayStopQueue.Num(), 0);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyTrafficScheduleAndGossipTest,
	"EnterpriseCounty.Wave6.Traffic.CommuterScheduleAndGossip",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyTrafficScheduleAndGossipTest::RunTest(const FString& Parameters)
{
	(void)Parameters;

	FCountyCommuterProfile Alice;
	Alice.CommuterId = 1;
	Alice.HomeDistrict = ECountyTrafficDistrict::Residential;
	Alice.WorkDistrict = ECountyTrafficDistrict::MainStreet;
	Alice.ShiftStartHour = 8.0f;
	Alice.ShiftLengthHours = 8.0f;
	Alice.Sociability = 0.9f;
	Alice.GossipTendency = 0.95f;
	Alice.Schedule = UCountyTrafficDirectorSubsystem::BuildDefaultCommuterSchedule(8.0f, 8.0f, Alice.HomeDistrict, Alice.WorkDistrict, false);

	TestEqual(TEXT("03:00 activity is Sleep"), UCountyTrafficDirectorSubsystem::ComputeCommuterActivityForHour(Alice, 3.0f, 2), ECountyCommuterActivity::Sleep);
	TestEqual(TEXT("07:45 activity is CommuteWork"), UCountyTrafficDirectorSubsystem::ComputeCommuterActivityForHour(Alice, 7.75f, 2), ECountyCommuterActivity::CommuteWork);
	TestEqual(TEXT("09:30 activity is WorkShift"), UCountyTrafficDirectorSubsystem::ComputeCommuterActivityForHour(Alice, 9.5f, 2), ECountyCommuterActivity::WorkShift);
	TestEqual(TEXT("11:45 activity is Lunch"), UCountyTrafficDirectorSubsystem::ComputeCommuterActivityForHour(Alice, 11.75f, 2), ECountyCommuterActivity::Lunch);
	TestEqual(TEXT("16:15 activity is CommuteHome"), UCountyTrafficDirectorSubsystem::ComputeCommuterActivityForHour(Alice, 16.25f, 2), ECountyCommuterActivity::CommuteHome);
	TestEqual(TEXT("18:30 activity is Leisure"), UCountyTrafficDirectorSubsystem::ComputeCommuterActivityForHour(Alice, 18.5f, 2), ECountyCommuterActivity::Leisure);

	// Needs decay during work and recover during lunch/sleep.
	Alice.CurrentActivity = ECountyCommuterActivity::WorkShift;
	const float HungerBeforeWork = Alice.Needs.Hunger;
	UCountyTrafficDirectorSubsystem::TickCommuterNeedsAndMood(Alice, 2.0f, 0.9f, 1.0f);
	TestTrue(TEXT("Hunger decreases during WorkShift"), Alice.Needs.Hunger < HungerBeforeWork);

	Alice.CurrentActivity = ECountyCommuterActivity::Lunch;
	const float HungerBeforeLunch = Alice.Needs.Hunger;
	UCountyTrafficDirectorSubsystem::TickCommuterNeedsAndMood(Alice, 0.75f, 0.9f, 1.0f);
	TestTrue(TEXT("Hunger recovers sharply during Lunch"), Alice.Needs.Hunger > HungerBeforeLunch);

	// District foot-traffic density drops in heavy rain and peaks on Main Street at lunch.
	const FCountyDistrictFootTrafficSample DryMain = UCountyTrafficDirectorSubsystem::EvaluateDistrictFootTraffic(ECountyTrafficDistrict::MainStreet, 12.5f, 3, 0.0f);
	const FCountyDistrictFootTrafficSample RainMain = UCountyTrafficDirectorSubsystem::EvaluateDistrictFootTraffic(ECountyTrafficDistrict::MainStreet, 12.5f, 3, 1.0f);
	TestTrue(TEXT("Main Street lunch density is substantial on clear weekday"), DryMain.Density01 > 0.5f);
	TestTrue(TEXT("Heavy rain significantly lowers pedestrian density"), RainMain.Density01 < DryMain.Density01);

	// Gossip propagation attenuates credibility, increments hop count, and updates trust/respect.
	FCountyCommuterProfile Bob = Alice;
	Bob.CommuterId = 2;
	FCountyRelationshipEdge Edge;
	Edge.FromCommuterId = 1;
	Edge.ToCommuterId = 2;
	Edge.Trust = 75.0f;
	Edge.Respect = 60.0f;
	Edge.Familiarity = 80.0f;

	FCountyGossipPacket Rumor;
	Rumor.RumorId = 42;
	Rumor.Topic = ECountyGossipTopic::BusinessService;
	Rumor.Sentiment = ECountyGossipSentiment::Positive;
	Rumor.OriginCommuterId = 1;
	Rumor.Intensity = 0.95f;
	Rumor.Credibility = 0.92f;
	Rumor.HopCount = 0;
	Rumor.MaxHops = 5;
	Rumor.CreatedSimHour = 10.0f;
	Rumor.ExpirySimHour = 48.0f;
	Rumor.HeardByCommuterIds.Add(1);

	FRandomStream TestRng(12345);
	FCountyGossipPacket Relayed;
	bool bRelayed = false;
	for (int32 Attempt = 0; Attempt < 10 && !bRelayed; ++Attempt)
	{
		bRelayed = UCountyTrafficDirectorSubsystem::PropagateGossipStep(Rumor, Alice, Bob, Edge, 12.0f, TestRng, Relayed);
	}
	TestTrue(TEXT("High-trust high-sociability gossip propagates"), bRelayed);
	TestEqual(TEXT("Hop count increments by 1"), Relayed.HopCount, 1);
	TestTrue(TEXT("Credibility attenuates on relay"), Relayed.Credibility < Rumor.Credibility);
	TestTrue(TEXT("Positive rumor improves relationship trust"), Edge.Trust > 75.0f);

	// Duplicate relay to same edge must be rejected.
	FCountyGossipPacket SecondTry;
	TestFalse(TEXT("Duplicate rumor on same edge is rejected"), UCountyTrafficDirectorSubsystem::PropagateGossipStep(Rumor, Alice, Bob, Edge, 13.0f, TestRng, SecondTry));

	// Full subsystem deterministic initialization check.
	UCountyTrafficDirectorSubsystem* Sub = NewObject<UCountyTrafficDirectorSubsystem>();
	Sub->InitializeCountyNetwork(202606);
	const FCountyTrafficSnapshot Snap = Sub->BuildSnapshot();
	TestTrue(TEXT("Road graph builds >= 20 intersections"), Snap.IntersectionCount >= 20);
	TestTrue(TEXT("Road graph builds >= 25 road segments"), Snap.RoadSegmentCount >= 25);
	TestTrue(TEXT("Parking stall catalog covers all 8 districts (>= 64 stalls)"), Snap.ParkingStallCount >= 64);
	TestEqual(TEXT("Commuter roster seeds 48 residents"), Snap.CommuterCount, 48);

	return true;
}

// ============================================================================
// Seasons & Wildlife Automation Tests
// ============================================================================

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountySeasonsAlmanacCurvesTest,
	"EnterpriseCounty.Wave6.Seasons.YearTemperatureAndDaylightCurves",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountySeasonsAlmanacCurvesTest::RunTest(const FString& Parameters)
{
	(void)Parameters;

	// Verify 4-season transitions across Northern Hemisphere latitude (41.5N).
	TestEqual(TEXT("Day 15 is Winter"), UCountyWildlifeAndSeasonsSubsystem::ComputeSeasonCalendar(15, 1, 41.5f).Season, ECountySeason::Winter);
	TestEqual(TEXT("Day 110 is Spring"), UCountyWildlifeAndSeasonsSubsystem::ComputeSeasonCalendar(110, 1, 41.5f).Season, ECountySeason::Spring);
	TestEqual(TEXT("Day 200 is Summer"), UCountyWildlifeAndSeasonsSubsystem::ComputeSeasonCalendar(200, 1, 41.5f).Season, ECountySeason::Summer);
	TestEqual(TEXT("Day 300 is Autumn"), UCountyWildlifeAndSeasonsSubsystem::ComputeSeasonCalendar(300, 1, 41.5f).Season, ECountySeason::Autumn);

	// Daylight length must peak near summer solstice (172) and trough near winter solstice (355).
	const FCountySolarAlmanac SummerSol = UCountyWildlifeAndSeasonsSubsystem::EvaluateSolarAlmanac(172, 41.5f);
	const FCountySolarAlmanac Equinox = UCountyWildlifeAndSeasonsSubsystem::EvaluateSolarAlmanac(81, 41.5f);
	const FCountySolarAlmanac WinterSol = UCountyWildlifeAndSeasonsSubsystem::EvaluateSolarAlmanac(355, 41.5f);
	TestTrue(TEXT("Summer solstice day exceeds 14.5h"), SummerSol.DayLengthHours > 14.5f);
	TestTrue(TEXT("Winter solstice day shorter than 9.8h"), WinterSol.DayLengthHours < 9.8f);
	TestTrue(TEXT("Equinox day length near 12h"), FMath::Abs(Equinox.DayLengthHours - 12.1f) < 0.5f);
	TestTrue(TEXT("Summer sunrise rises north of due east (< 75 deg)"), SummerSol.SunriseAzimuthDeg < 75.0f);
	TestTrue(TEXT("Winter sunrise rises south of due east (> 105 deg)"), WinterSol.SunriseAzimuthDeg > 105.0f);

	// Temperature must be colder in January than July and colder at 05:00 than 15:00.
	const FCountyTemperatureSample JanDawn = UCountyWildlifeAndSeasonsSubsystem::EvaluateTemperature(22, 5.0f, 41.5f);
	const FCountyTemperatureSample JanAfternoon = UCountyWildlifeAndSeasonsSubsystem::EvaluateTemperature(22, 15.0f, 41.5f);
	const FCountyTemperatureSample JulAfternoon = UCountyWildlifeAndSeasonsSubsystem::EvaluateTemperature(205, 15.0f, 41.5f);
	TestTrue(TEXT("January afternoon warmer than January dawn"), JanAfternoon.AmbientTempC > JanDawn.AmbientTempC);
	TestTrue(TEXT("July afternoon much warmer than January afternoon"), JulAfternoon.AmbientTempC > JanAfternoon.AmbientTempC + 15.0f);
	TestTrue(TEXT("January dawn carries strong frost risk"), JanDawn.FrostRisk01 > 0.5f);

	// Growing degree days are 0 in winter freeze and positive in summer warmth.
	const float WinterGDD = UCountyWildlifeAndSeasonsSubsystem::ComputeDailyGDD(JanDawn.DailyLowC, JanAfternoon.DailyHighC, 10.0f, 30.0f);
	const float SummerGDD = UCountyWildlifeAndSeasonsSubsystem::ComputeDailyGDD(18.0f, 30.0f, 10.0f, 30.0f);
	TestEqual(TEXT("Sub-base winter day yields 0 GDD"), WinterGDD, 0.0f, 0.01f);
	TestEqual(TEXT("Warm 18/30C day yields 14 GDD"), SummerGDD, 14.0f, 0.01f);

	// Verify 365-day continuous finite temperature and daylight sweep.
	for (int32 Day = 1; Day <= 365; ++Day)
	{
		const FCountySolarAlmanac Sol = UCountyWildlifeAndSeasonsSubsystem::EvaluateSolarAlmanac(Day, 41.5f);
		const FCountyTemperatureSample T = UCountyWildlifeAndSeasonsSubsystem::EvaluateTemperature(Day, 14.0f, 41.5f);
		TestTrue(TEXT("Solar day length stays finite and bounded"), FMath::IsFinite(Sol.DayLengthHours) && Sol.DayLengthHours > 4.0f && Sol.DayLengthHours < 20.0f);
		TestTrue(TEXT("Ambient temperature stays finite"), FMath::IsFinite(T.AmbientTempC));
	}

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountySeasonsSnowAndFoliageTest,
	"EnterpriseCounty.Wave6.Seasons.SnowAccumulationMeltAndFoliage",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountySeasonsSnowAndFoliageTest::RunTest(const FString& Parameters)
{
	(void)Parameters;

	// Freezing snowfall accumulates depth.
	float SnowRate = 0.0f;
	float MeltRate = 0.0f;
	const float AfterStorm = UCountyWildlifeAndSeasonsSubsystem::StepSnowDepth(2.0f, -4.5f, 6.0f, 0.1f, 3.0f, 4.0f, SnowRate, MeltRate);
	TestTrue(TEXT("Heavy freezing precipitation produces positive snowfall rate"), SnowRate > 5.0f);
	TestTrue(TEXT("Snow depth increases during winter storm"), AfterStorm > 20.0f);

	// Warm sunny rain-on-snow melts rapidly.
	const float AfterThaw = UCountyWildlifeAndSeasonsSubsystem::StepSnowDepth(AfterStorm, 12.0f, 5.0f, 0.8f, 4.0f, 3.0f, SnowRate, MeltRate);
	TestEqual(TEXT("No new snowfall at +12C"), SnowRate, 0.0f, 0.001f);
	TestTrue(TEXT("Positive melt rate at +12C"), MeltRate > 4.0f);
	TestTrue(TEXT("Snowpack shrinks significantly during thaw"), AfterThaw < AfterStorm - 10.0f);

	// Foliage ramp shifts green (summer) -> gold/crimson (autumn) -> bare (winter).
	const FCountySnowAndFoliageState SummerLeaf = UCountyWildlifeAndSeasonsSubsystem::EvaluateFoliageAndPollen(190, 24.0f, 0.0f, 0.0f, 0.0f, 0.0f);
	const FCountySnowAndFoliageState AutumnLeaf = UCountyWildlifeAndSeasonsSubsystem::EvaluateFoliageAndPollen(298, 12.0f, 0.0f, 0.0f, 0.0f, 0.0f);
	const FCountySnowAndFoliageState WinterLeaf = UCountyWildlifeAndSeasonsSubsystem::EvaluateFoliageAndPollen(20, -2.0f, 0.0f, 18.0f, 0.0f, 0.0f);
	const FCountySnowAndFoliageState SpringPollen = UCountyWildlifeAndSeasonsSubsystem::EvaluateFoliageAndPollen(132, 18.0f, 0.0f, 0.0f, 0.0f, 0.0f);

	TestTrue(TEXT("Summer foliage dominated by green"), SummerLeaf.FoliageGreenWeight > 0.85f);
	TestTrue(TEXT("Autumn foliage exhibits strong gold/crimson shift"), (AutumnLeaf.FoliageGoldWeight + AutumnLeaf.FoliageCrimsonWeight) > 0.45f);
	TestTrue(TEXT("Winter foliage dominated by bare branches"), WinterLeaf.FoliageBareWeight > 0.9f);
	TestTrue(TEXT("Spring pollen peaks above alert threshold"), SpringPollen.PollenIndex > 70.0f);
	TestTrue(TEXT("Freezing snowpack triggers elevated road ice risk"), WinterLeaf.RoadIceRisk01 > 0.7f);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyWildlifeRoadCrossingAndSpookTest,
	"EnterpriseCounty.Wave6.Seasons.DeerCrossingRiskAndHerdSpook",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyWildlifeRoadCrossingAndSpookTest::RunTest(const FString& Parameters)
{
	(void)Parameters;

	// Dawn/dusk and autumn rut drastically elevate deer road-crossing risk vs midday summer.
	const FCountySolarAlmanac AutumnSolar = UCountyWildlifeAndSeasonsSubsystem::EvaluateSolarAlmanac(305, 41.5f);
	const FCountyWildlifeRoadCrossingRisk SummerNoon = UCountyWildlifeAndSeasonsSubsystem::EvaluateRoadCrossingRisk(
		ECountyWildlifeSpecies::Deer, ECountySeasonRegion::RuralGateway, 13.0f, 190, 41.5f, 35.0f);
	const FCountyWildlifeRoadCrossingRisk AutumnDawn = UCountyWildlifeAndSeasonsSubsystem::EvaluateRoadCrossingRisk(
		ECountyWildlifeSpecies::Deer, ECountySeasonRegion::RuralGateway, AutumnSolar.SunriseHour, 305, 41.5f, 35.0f);
	const FCountyWildlifeRoadCrossingRisk AutumnDusk = UCountyWildlifeAndSeasonsSubsystem::EvaluateRoadCrossingRisk(
		ECountyWildlifeSpecies::Deer, ECountySeasonRegion::ForestRidge, AutumnSolar.SunsetHour, 305, 41.5f, 35.0f);

	TestTrue(TEXT("Autumn dawn flagged as dawn window"), AutumnDawn.bInDawnWindow);
	TestTrue(TEXT("Autumn dusk flagged as dusk window"), AutumnDusk.bInDuskWindow);
	TestTrue(TEXT("Day 305 flagged as deer rut season"), AutumnDawn.bInRutSeason);
	TestTrue(TEXT("Autumn rut dawn risk far exceeds summer midday"), AutumnDawn.RiskScore01 > SummerNoon.RiskScore01 + 0.45f);
	TestTrue(TEXT("Autumn rut dusk advises reduced speed"), AutumnDusk.RecommendedCautionKmh < 55.0f);

	// Herd spook and flee vector away from threat.
	FCountyHerdGroup DeerHerd;
	DeerHerd.HerdId = 1;
	DeerHerd.Species = ECountyWildlifeSpecies::Deer;
	DeerHerd.CenterLocation = FVector(1000.0f, 0.0f, 0.0f);
	FCountyHerdMember Buck;
	Buck.MemberId = 1;
	DeerHerd.Members.Add(Buck);

	const FVector ThreatPos = FVector(0.0f, 0.0f, 0.0f);
	const bool bSpooked = UCountyWildlifeAndSeasonsSubsystem::TriggerHerdSpook(DeerHerd, ThreatPos, 0.9f, 10.0f);
	TestTrue(TEXT("Close loud threat spooks deer herd"), bSpooked);
	TestEqual(TEXT("Spooked herd enters SpookedFleeing"), DeerHerd.BehaviorState, ECountyHerdBehaviorState::SpookedFleeing);
	TestTrue(TEXT("Herd flees away from threat (+X direction)"), DeerHerd.TargetLocation.X > DeerHerd.CenterLocation.X + 5000.0f);

	FRandomStream Rng(99);
	const float StartX = DeerHerd.CenterLocation.X;
	UCountyWildlifeAndSeasonsSubsystem::StepHerdBehavior(DeerHerd, 7.0f, 305, 41.5f, 10.0f, 2.0f, FVector::ZeroVector, FVector::ZeroVector, FVector::ZeroVector, Rng);
	TestTrue(TEXT("Fleeing herd displaces away from threat during step"), DeerHerd.CenterLocation.X > StartX);

	// Verify hunting rule engine blocks protected species and out-of-season requests.
	FCountyWildlifeZoneRule HuntZone;
	HuntZone.ZoneId = 3;
	HuntZone.ZoneType = ECountyHuntingZoneType::GeneralHunting;
	HuntZone.OpenSeasonStartDay = 285;
	HuntZone.OpenSeasonEndDay = 365;
	HuntZone.DailyBagLimit = 2;
	HuntZone.bRequiresLicense = true;
	HuntZone.PermittedSpecies = { ECountyWildlifeSpecies::Deer, ECountyWildlifeSpecies::Elk };

	TestFalse(TEXT("Bald Eagle is always federally protected"), UCountyWildlifeAndSeasonsSubsystem::CheckHuntingOrFishingPermission(HuntZone, ECountyWildlifeSpecies::BaldEagle, 300, 0, true).bPermitted);
	TestFalse(TEXT("Out-of-season deer hunt denied"), UCountyWildlifeAndSeasonsSubsystem::CheckHuntingOrFishingPermission(HuntZone, ECountyWildlifeSpecies::Deer, 150, 0, true).bPermitted);
	TestFalse(TEXT("Unlicensed deer hunt denied"), UCountyWildlifeAndSeasonsSubsystem::CheckHuntingOrFishingPermission(HuntZone, ECountyWildlifeSpecies::Deer, 300, 0, false).bPermitted);
	TestTrue(TEXT("Valid licensed in-season deer hunt permitted"), UCountyWildlifeAndSeasonsSubsystem::CheckHuntingOrFishingPermission(HuntZone, ECountyWildlifeSpecies::Deer, 300, 0, true).bPermitted);

	// Full ecosystem subsystem deterministic initialization and sighting journal.
	UCountyWildlifeAndSeasonsSubsystem* Eco = NewObject<UCountyWildlifeAndSeasonsSubsystem>();
	Eco->InitializeWorldEcosystem(202607, 41.5f, 305);
	TestTrue(TEXT("Ecosystem spawns >= 12 wildlife groups"), Eco->GetActiveHerds().Num() >= 12);
	const int32 SightingId = Eco->RecordWildlifeSighting(Eco->GetActiveHerds()[0].HerdId, 0.92f, TEXT("Dawn buck sighting"));
	TestTrue(TEXT("Sighting journal records entry"), SightingId != INDEX_NONE);
	TestEqual(TEXT("First sighting increments discovered species count"), Eco->GetDiscoveredSpeciesCount(), 1);
	const FCountyPredatorPreyBalance Balance = Eco->GetPredatorPreyBalance();
	TestTrue(TEXT("Ecosystem balance includes herbivores and carnivores"), Balance.TotalHerbivores > 0 && Balance.TotalCarnivores > 0);

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
