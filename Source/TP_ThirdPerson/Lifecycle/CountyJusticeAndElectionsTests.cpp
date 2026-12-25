// Copyright Epic Games, Inc. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "Lifecycle/CountyJusticeAndElections.h"
#include "Lifecycle/CountyPrisonAndCourthouse.h"

#include "Engine/GameInstance.h"
#include "Misc/AutomationTest.h"

#include <initializer_list>

namespace
{
	UCountyJusticeAndElectionsSubsystem* MakeJusticeSubsystemForTest()
	{
		UGameInstance* GI = NewObject<UGameInstance>(GetTransientPackage());
		UCountyJusticeAndElectionsSubsystem* Sub = NewObject<UCountyJusticeAndElectionsSubsystem>(GI);
		Sub->ResetToDefaultCountyState();
		return Sub;
	}
} // namespace

// ----------------------------------------------------------------------------
// 1. Evidence Chain-of-Custody & Tampering Detection
// ----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyJusticeEvidenceChainTest,
	"EnterpriseCounty.Wave6.Justice.EvidenceChainAndTampering",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyJusticeEvidenceChainTest::RunTest(const FString& Parameters)
{
	UCountyJusticeAndElectionsSubsystem* Sub = MakeJusticeSubsystemForTest();
	const int32 CaseId = Sub->OpenCase(TEXT("INC-EV-01"), TEXT("DEF_A"), TEXT("VIC_A"), TEXT("DEP_SMITH"), TEXT("FEL-GRAND"), 0, 1250000);
	TestTrue(TEXT("Case opened"), CaseId > 0);

	// Collecting duplicate event ID must dedupe to same EvidenceId.
	const int32 EvId1 = Sub->CollectEvidence(CaseId, TEXT("EVT-100"), ECountyJusticeEvidenceKind::ForensicSample, TEXT("Latent print"), TEXT("DEP_SMITH"), TEXT("DEF_A"), 0.85f);
	const int32 EvIdDup = Sub->CollectEvidence(CaseId, TEXT("EVT-100"), ECountyJusticeEvidenceKind::ForensicSample, TEXT("Latent print"), TEXT("DEP_SMITH"), TEXT("DEF_A"), 0.85f);
	TestEqual(TEXT("Duplicate event ID dedupes"), EvId1, EvIdDup);
	TestTrue(TEXT("Initial integrity valid"), Sub->VerifyEvidenceIntegrity(EvId1));

	// Unsealed evidence must be excluded.
	FString Reason;
	TestFalse(TEXT("Unsealed evidence excluded"), Sub->RuleEvidenceAdmissibility(EvId1, TEXT("JUDGE_1"), Reason));

	// Proper seal -> lab intake -> lab test -> admit succeeds on second evidence item.
	const int32 EvId2 = Sub->CollectEvidence(CaseId, TEXT("EVT-101"), ECountyJusticeEvidenceKind::CameraRecording, TEXT("Lot CCTV clip"), TEXT("DEP_SMITH"), TEXT("DEF_A"), 0.90f);
	TestTrue(TEXT("Seal evidence"), Sub->SealEvidence(EvId2, TEXT("DEP_SMITH"), TEXT("LOCKER_A")));
	TestTrue(TEXT("Transfer custody valid"), Sub->TransferEvidenceCustody(EvId2, TEXT("LOCKER_A"), TEXT("CLERK_1"), TEXT("Vault")));
	TestFalse(TEXT("Transfer from wrong custodian rejected"), Sub->TransferEvidenceCustody(EvId2, TEXT("WRONG_USER"), TEXT("CLERK_2"), TEXT("Vault")));
	TestTrue(TEXT("Submit to lab"), Sub->SubmitEvidenceToLab(EvId2, TEXT("LAB_TECH_1")));
	TestTrue(TEXT("Lab test completes"), Sub->CompleteEvidenceLabTest(EvId2, TEXT("LAB_TECH_1"), true, 0.92f, TEXT("Clear face & plate match")));
	TestTrue(TEXT("Admitted after clean chain"), Sub->RuleEvidenceAdmissibility(EvId2, TEXT("JUDGE_1"), Reason));

	// Tampered evidence must fail integrity and be excluded.
	TestTrue(TEXT("Tamper simulation succeeds"), Sub->ReportEvidenceTamperingSimulation(EvId2, TEXT("ALTERED_FRAME")));
	TestFalse(TEXT("Integrity fails after tamper"), Sub->VerifyEvidenceIntegrity(EvId2));
	TestFalse(TEXT("Tampered evidence excluded"), Sub->RuleEvidenceAdmissibility(EvId2, TEXT("JUDGE_1"), Reason));

	FCountyJusticeEvidenceItem Item;
	TestTrue(TEXT("Fetch evidence item"), Sub->GetEvidence(EvId2, Item));
	TestTrue(TEXT("Custody history recorded multiple hops"), Item.CustodyHistory.Num() >= 4);
	return true;
}

// ----------------------------------------------------------------------------
// 2. Warrant Lifecycle, Conflict Recusal & Fruit-of-Poisonous-Tree Suppression
// ----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyJusticeWarrantLifecycleTest,
	"EnterpriseCounty.Wave6.Justice.WarrantLifecycleAndSuppression",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyJusticeWarrantLifecycleTest::RunTest(const FString& Parameters)
{
	UCountyJusticeAndElectionsSubsystem* Sub = MakeJusticeSubsystemForTest();
	const int32 CaseId = Sub->OpenCase(TEXT("INC-WAR-01"), TEXT("DEF_B"), TEXT("VIC_B"), TEXT("DEP_JONES"), TEXT("FEL-FRAUD"), 1, 500000);

	// Low probable cause warrant should be denied/recalled.
	TArray<int32> EmptyEv;
	const int32 WeakWarrantId = Sub->RequestWarrant(CaseId, ECountyWarrantType::Search, TEXT("DEF_B"), TEXT("Warehouse"), TEXT("DEP_JONES"), TEXT("Hunch only"), EmptyEv, false);
	FString Decision;
	const TArray<FString> NoConflicts;
	TestFalse(TEXT("Weak probable cause warrant denied"), Sub->ReviewAndIssueWarrant(WeakWarrantId, TEXT("JUDGE_OK"), NoConflicts, 86400, Decision));

	// Strong corroborated evidence warrant.
	const int32 EvA = Sub->CollectEvidence(CaseId, TEXT("EVT-W1"), ECountyJusticeEvidenceKind::FinancialLedger, TEXT("Doctored invoice"), TEXT("DEP_JONES"), TEXT("DEF_B"), 0.88f);
	const int32 EvB = Sub->CollectEvidence(CaseId, TEXT("EVT-W2"), ECountyJusticeEvidenceKind::WitnessStatement, TEXT("Bookkeeper affidavit"), TEXT("DEP_JONES"), TEXT("DEF_B"), 0.84f);
	Sub->SealEvidence(EvA, TEXT("DEP_JONES"), TEXT("LOCKER_B"));
	Sub->SealEvidence(EvB, TEXT("DEP_JONES"), TEXT("LOCKER_B"));

	TArray<int32> StrongEv;
	StrongEv.Add(EvA);
	StrongEv.Add(EvB);
	const int32 SearchWarrantId = Sub->RequestWarrant(CaseId, ECountyWarrantType::Search, TEXT("DEF_B"), TEXT("OfficeSuite2"), TEXT("DEP_JONES"), TEXT("Corroborated ledger fraud"), StrongEv, false);

	// Conflicted judge (same as requesting officer) must be blocked.
	TestFalse(TEXT("Officer cannot sign own warrant"), Sub->ReviewAndIssueWarrant(SearchWarrantId, TEXT("DEP_JONES"), NoConflicts, 86400, Decision));

	// Independent judge issues warrant.
	TestTrue(TEXT("Independent judge issues warrant"), Sub->ReviewAndIssueWarrant(SearchWarrantId, TEXT("JUDGE_INDEP"), NoConflicts, 3600, Decision));
	TestEqual(TEXT("Active warrant lookup"), Sub->GetActiveWarrantsForActor(TEXT("DEF_B")).Num(), 1);

	// Evidence collected under this warrant gets suppressed if warrant is quashed.
	const int32 SeizedEv = Sub->CollectEvidence(CaseId, TEXT("EVT-W3"), ECountyJusticeEvidenceKind::DigitalLog, TEXT("Seized drive"), TEXT("DEP_JONES"), TEXT("DEF_B"), 0.90f, SearchWarrantId);
	TestTrue(TEXT("Seal seized drive"), Sub->SealEvidence(SeizedEv, TEXT("DEP_JONES"), TEXT("LOCKER_B")));
	TestTrue(TEXT("Quash warrant"), Sub->QuashWarrant(SearchWarrantId, TEXT("JUDGE_INDEP"), TEXT("Scope exceeded")));

	FCountyJusticeEvidenceItem SeizedItem;
	TestTrue(TEXT("Fetch seized evidence"), Sub->GetEvidence(SeizedEv, SeizedItem));
	TestEqual(TEXT("Quashed warrant suppresses dependent evidence"), SeizedItem.Status, ECountyJusticeEvidenceStatus::Excluded);

	// Expiry check.
	const int32 ArrestWarrantId = Sub->RequestWarrant(CaseId, ECountyWarrantType::Arrest, TEXT("DEF_B"), TEXT("Residence"), TEXT("DEP_JONES"), TEXT("Arrest affidavit"), StrongEv, true);
	TestTrue(TEXT("Issue arrest warrant"), Sub->ReviewAndIssueWarrant(ArrestWarrantId, TEXT("JUDGE_INDEP"), NoConflicts, 3600, Decision));
	Sub->SetSimulationClockSeconds(Sub->GetSimulationClockSeconds() + 7200);
	TestEqual(TEXT("One overdue warrant expires"), Sub->ExpireOverdueWarrants(), 1);
	TestFalse(TEXT("Expired warrant cannot execute"), Sub->ExecuteWarrant(ArrestWarrantId, TEXT("DEP_JONES")));
	return true;
}

// ----------------------------------------------------------------------------
// 3. Bail Schedule, Surety Bond, Forfeiture & Bench Warrant
// ----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyJusticeBailBondTest,
	"EnterpriseCounty.Wave6.Justice.BailBondAndForfeiture",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyJusticeBailBondTest::RunTest(const FString& Parameters)
{
	UCountyJusticeAndElectionsSubsystem* Sub = MakeJusticeSubsystemForTest();
	const int32 CapCase = Sub->OpenCase(TEXT("INC-B1"), TEXT("DEF_CAP"), TEXT("VIC_1"), TEXT("DEP_1"), TEXT("CAP-HOMICIDE"), 0);
	FCountyCourtBailRecord CapBail;
	TestTrue(TEXT("Capital bail schedule set"), Sub->SetBailSchedule(CapCase, 0.9f, true, CapBail));
	TestEqual(TEXT("Capital felony denies bail"), CapBail.BailType, ECountyCourtBailType::DeniedNoBail);

	const int32 FelCase = Sub->OpenCase(TEXT("INC-B2"), TEXT("DEF_FEL"), TEXT("VIC_2"), TEXT("DEP_1"), TEXT("FEL-GRAND"), 1);
	FCountyCourtBailRecord FelBail;
	TestTrue(TEXT("Felony bail schedule set"), Sub->SetBailSchedule(FelCase, 0.5f, false, FelBail));
	TestTrue(TEXT("Felony cash bail positive"), FelBail.RequiredAmountCents > 0);
	TestFalse(TEXT("Underpaid cash bail rejected"), Sub->PostBail(FelCase, TEXT("DEF_FEL"), ECountyCourtBailType::CashBail, FelBail.RequiredAmountCents - 100));
	TestTrue(TEXT("Full cash bail accepted"), Sub->PostBail(FelCase, TEXT("DEF_FEL"), ECountyCourtBailType::CashBail, FelBail.RequiredAmountCents));

	const int64 TreasuryBefore = Sub->GetCountyTreasuryCents();
	int32 BenchWarrantId = 0;
	TestTrue(TEXT("Bail forfeiture issues bench warrant"), Sub->ForfeitBailAndIssueBenchWarrant(FelCase, TEXT("JUDGE_1"), BenchWarrantId));
	TestTrue(TEXT("Bench warrant ID valid"), BenchWarrantId > 0);
	TestEqual(TEXT("Treasury credited forfeited bail"), Sub->GetCountyTreasuryCents(), TreasuryBefore + FelBail.RequiredAmountCents);

	// Refund cash bail on dismissal/exoneration.
	const int32 RefCase = Sub->OpenCase(TEXT("INC-B3"), TEXT("DEF_REF"), TEXT(""), TEXT("DEP_1"), TEXT("MIS-ASSAULT"), 0);
	FCountyCourtBailRecord RefBail;
	Sub->SetBailSchedule(RefCase, 0.2f, false, RefBail);
	Sub->PostBail(RefCase, TEXT("DEF_REF"), ECountyCourtBailType::CashBail, RefBail.RequiredAmountCents);
	const int64 Refunded = Sub->ExonerateAndRefundBail(RefCase);
	TestEqual(TEXT("Cash bail fully refunded"), Refunded, RefBail.RequiredAmountCents);
	return true;
}

// ----------------------------------------------------------------------------
// 4. Plea Bargain Engine
// ----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyJusticePleaBargainTest,
	"EnterpriseCounty.Wave6.Justice.PleaBargainEngine",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyJusticePleaBargainTest::RunTest(const FString& Parameters)
{
	UCountyJusticeAndElectionsSubsystem* Sub = MakeJusticeSubsystemForTest();
	const int32 CaseId = Sub->OpenCase(TEXT("INC-PLEA-1"), TEXT("DEF_P"), TEXT("VIC_P"), TEXT("DEP_P"), TEXT("FEL-GRAND"), 0, 200000);
	const int32 EvId = Sub->CollectEvidence(CaseId, TEXT("EVT-P1"), ECountyJusticeEvidenceKind::CameraRecording, TEXT("Dashcam"), TEXT("DEP_P"), TEXT("DEF_P"), 0.85f);
	Sub->SealEvidence(EvId, TEXT("DEP_P"), TEXT("LOCKER"));
	FString Reason;
	Sub->RuleEvidenceAdmissibility(EvId, TEXT("JUDGE_P"), Reason);
	Sub->FileFormalCharges(CaseId, TEXT("DA_1"));

	FCountyCourtPleaOffer Offer;
	TestTrue(TEXT("Plea offer generated"), Sub->GeneratePleaOffer(CaseId, 0.65f, Offer));
	TestEqual(TEXT("Grand larceny reduces to petty larceny"), Offer.OfferedChargeCode, FString(TEXT("MIS-PETTY")));
	TestTrue(TEXT("Accept plea offer"), Sub->RespondToPleaOffer(CaseId, true, 0, 0, TEXT("JUDGE_P")));

	FCountyCourtCaseRecord CaseRec;
	Sub->GetCase(CaseId, CaseRec);
	TestEqual(TEXT("Case transitions to Sentenced"), CaseRec.Status, ECountyCourtCaseStatus::Sentenced);
	TestTrue(TEXT("Sentence imposed flag true"), CaseRec.Sentence.bImposed);
	return true;
}

// ----------------------------------------------------------------------------
// 5. Jury Pool & Deliberation Determinism
// ----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyJusticeJuryDeliberationTest,
	"EnterpriseCounty.Wave6.Justice.JuryDeliberationDeterminism",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyJusticeJuryDeliberationTest::RunTest(const FString& Parameters)
{
	const TArray<FCountyCourtJuror> PoolA = UCountyJusticeAndElectionsSubsystem::GenerateJuryPool(12, 4242);
	const TArray<FCountyCourtJuror> PoolB = UCountyJusticeAndElectionsSubsystem::GenerateJuryPool(12, 4242);
	TestEqual(TEXT("Jury pool deterministic size"), PoolA.Num(), 12);
	TestEqual(TEXT("Same seed yields identical jurors"), PoolA[0].DisplayName, PoolB[0].DisplayName);

	const FCountyCourtJuryDeliberationResult StrongResult =
		UCountyJusticeAndElectionsSubsystem::SimulateJuryDeliberation(PoolA, ECountyCourtChargeTier::Felony, 0.96f, 0.4f, 0.85f, 6);
	TestEqual(TEXT("Overwhelming evidence convicts unanimously"), StrongResult.Verdict, ECountyCourtVerdictType::Guilty);
	TestTrue(TEXT("Guilty verdict is unanimous"), StrongResult.bUnanimous);

	const FCountyCourtJuryDeliberationResult WeakResult =
		UCountyJusticeAndElectionsSubsystem::SimulateJuryDeliberation(PoolA, ECountyCourtChargeTier::Felony, 0.12f, 0.80f, 0.45f, 6);
	TestEqual(TEXT("Weak evidence acquits unanimously"), WeakResult.Verdict, ECountyCourtVerdictType::NotGuilty);
	return true;
}

// ----------------------------------------------------------------------------
// 6. Sentencing Matrix, Time-Served Credit & No Retroactivity
// ----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyJusticeSentencingTest,
	"EnterpriseCounty.Wave6.Justice.SentencingMatrixAndRetroactivity",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyJusticeSentencingTest::RunTest(const FString& Parameters)
{
	UCountyJusticeAndElectionsSubsystem* Sub = MakeJusticeSubsystemForTest();
	const int32 CaseId = Sub->OpenCase(TEXT("INC-S1"), TEXT("DEF_S"), TEXT("VIC_S"), TEXT("DEP_S"), TEXT("FEL-ROBBERY"), 1, 300000);
	Sub->AddPretrialDetentionDays(CaseId, 15);
	const int32 Ev = Sub->CollectEvidence(CaseId, TEXT("EVT-S1"), ECountyJusticeEvidenceKind::ForensicSample, TEXT("Evidence"), TEXT("DEP_S"), TEXT("DEF_S"), 0.98f);
	Sub->SealEvidence(Ev, TEXT("DEP_S"), TEXT("LOCKER"));
	Sub->SubmitEvidenceToLab(Ev, TEXT("LAB"));
	Sub->CompleteEvidenceLabTest(Ev, TEXT("LAB"), true, 0.99f, TEXT("Positive match"));
	FString AdmReason;
	Sub->RuleEvidenceAdmissibility(Ev, TEXT("JUDGE_S"), AdmReason);

	// Enact a new ordinance AFTER case opened -> LawVersion advances to 2, case must keep LawVersion 1.
	const int32 BillId = Sub->DraftOrdinanceBill(TEXT("Sales Tax Update"), TEXT("Adjust rate"), ECountyOrdinanceType::SalesTax, TEXT("COUNCIL_1"), 700);
	FString ValMsg;
	Sub->ValidateOrdinanceBill(BillId, ValMsg);
	Sub->OpenBillForCouncilVote(BillId);
	Sub->CastCouncilVote(BillId, ECountyElectionOffice::CouncilDistrict1, true);
	Sub->CastCouncilVote(BillId, ECountyElectionOffice::CouncilDistrict2, true);
	Sub->FinalizeCouncilVote(BillId);
	Sub->ExecutiveSignOrVetoBill(BillId, true, TEXT("Approved"));
	Sub->PublishAndEnactBill(BillId);
	TestEqual(TEXT("Active county law version incremented"), Sub->GetCurrentLawVersion(), 2);

	FCountyCourtJuryDeliberationResult JuryRes;
	Sub->RunJuryTrialAndDeliberation(CaseId, 9001, 0.25f, 0.95f, JuryRes);
	FCountyCourtSentence Sent;
	TestTrue(TEXT("Sentence imposed after conviction"), Sub->ImposeSentence(CaseId, TEXT("JUDGE_S"), 0.6f, 0.1f, Sent));
	TestEqual(TEXT("Case retains incident law version 1"), Sent.AppliedLawVersion, 1);
	TestEqual(TEXT("Pretrial detention credited"), Sent.TimeServedCreditDays, 15);
	TestEqual(TEXT("Net jail subtracts credit"), Sent.NetJailDays, Sent.GrossJailDays - 15);

	FCountyCourtChargeDefinition Def;
	Sub->GetChargeDefinition(TEXT("FEL-ROBBERY"), Def);
	TestTrue(TEXT("Fine stays within statutory bounds"), Sent.FineCents >= Def.MinFineCents && Sent.FineCents <= Def.MaxFineCents);
	TestTrue(TEXT("Gross jail stays within statutory bounds"), Sent.GrossJailDays >= Def.MinJailDays && Sent.GrossJailDays <= Def.MaxJailDays);
	return true;
}

// ----------------------------------------------------------------------------
// 7. Appeals, Reversal Refunds, Expungement & Conflict Recusal
// ----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyJusticeAppealsExpungementTest,
	"EnterpriseCounty.Wave6.Justice.AppealsAndExpungement",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyJusticeAppealsExpungementTest::RunTest(const FString& Parameters)
{
	UCountyJusticeAndElectionsSubsystem* Sub = MakeJusticeSubsystemForTest();
	const int32 CaseId = Sub->OpenCase(TEXT("INC-APP-1"), TEXT("DEF_A"), TEXT("VIC_A"), TEXT("DEP_A"), TEXT("MIS-PETTY"), 0);
	FString AssignedJudge;
	const TArray<FString> Conflicts;
	// Requesting the investigating officer as judge must trigger automatic NPC recusal replacement.
	TestTrue(TEXT("Assign judge handles conflict"), Sub->AssignJudgeAndCounsel(CaseId, TEXT("DEP_A"), TEXT("DA"), TEXT("PD"), Conflicts, AssignedJudge));
	TestNotEqual(TEXT("Conflicted officer replaced by NPC judge"), AssignedJudge, FString(TEXT("DEP_A")));

	const int32 Ev = Sub->CollectEvidence(CaseId, TEXT("EVT-APP-1"), ECountyJusticeEvidenceKind::CameraRecording, TEXT("Video"), TEXT("DEP_A"), TEXT("DEF_A"), 0.90f);
	Sub->SealEvidence(Ev, TEXT("DEP_A"), TEXT("LOCKER"));
	FString Reason;
	Sub->RuleEvidenceAdmissibility(Ev, AssignedJudge, Reason);
	Sub->FileFormalCharges(CaseId, TEXT("DA"));
	FCountyCourtPleaOffer Offer;
	Sub->GeneratePleaOffer(CaseId, 0.5f, Offer);
	Sub->RespondToPleaOffer(CaseId, true, 0, 0, AssignedJudge);

	// Test expungement fails before wait period, succeeds after wait period with paid restitution.
	TestFalse(TEXT("Expungement denied too early"), Sub->RequestExpungement(CaseId, 10, true, 0, Reason));
	TestFalse(TEXT("Expungement denied unpaid restitution"), Sub->RequestExpungement(CaseId, 400, false, 0, Reason));
	TestTrue(TEXT("Appeal filed"), Sub->FileAppeal(CaseId, ECountyCourtAppealGround::ProceduralError, TEXT("Improper instruction")));
	TestFalse(TEXT("Trial judge cannot hear own appeal"), Sub->ResolveAppeal(CaseId, AssignedJudge, true, false, 0.0f, TEXT("Conflict")));
	TestTrue(TEXT("Independent appellate judge reverses"), Sub->ResolveAppeal(CaseId, TEXT("APPELLATE_JUDGE_1"), true, false, 0.0f, TEXT("Conviction vacated")));

	FCountyCourtCaseRecord Rec;
	Sub->GetCase(CaseId, Rec);
	TestEqual(TEXT("Case status AppealReversed"), Rec.Status, ECountyCourtCaseStatus::AppealReversed);
	TestTrue(TEXT("Fine refunded on reversal"), Rec.Appeal.RefundedFineCents > 0);
	return true;
}

// ----------------------------------------------------------------------------
// 8. Elections: Plurality, Runoff, Ranked-Choice IRV & Campaign Budgets
// ----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyJusticeElectionsTest,
	"EnterpriseCounty.Wave6.Justice.ElectionTallyRunoffAndIRV",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyJusticeElectionsTest::RunTest(const FString& Parameters)
{
	// Pure IRV test: Candidate 1 leads round 1 but loses after candidate 3 is eliminated and transfers to 2.
	TArray<int32> Cands = { 1, 2, 3 };
	TArray<FCountyElectionBallot> Ballots;
	auto AddB = [&Ballots](const TCHAR* Id, std::initializer_list<int32> Prefs)
	{
		FCountyElectionBallot B;
		B.VoterId = Id;
		for (int32 P : Prefs) { B.RankedCandidateIds.Add(P); }
		Ballots.Add(B);
	};
	AddB(TEXT("V1"), { 1, 3, 2 });
	AddB(TEXT("V2"), { 1, 3, 2 });
	AddB(TEXT("V3"), { 1, 3, 2 });
	AddB(TEXT("V4"), { 1, 3, 2 });
	AddB(TEXT("V5"), { 2, 3, 1 });
	AddB(TEXT("V6"), { 2, 3, 1 });
	AddB(TEXT("V7"), { 2, 3, 1 });
	AddB(TEXT("V8"), { 3, 2, 1 });
	AddB(TEXT("V9"), { 3, 2, 1 });

	const FCountyElectionTallyResult Irv = UCountyJusticeAndElectionsSubsystem::TallyRankedChoiceIRV(Cands, Ballots, 101);
	TestEqual(TEXT("IRV runs 2 rounds"), Irv.Rounds.Num(), 2);
	TestEqual(TEXT("IRV transfers 3->2 so candidate 2 wins majority"), Irv.WinnerCandidateId, 2);
	TestTrue(TEXT("IRV achieves majority"), Irv.bMajorityAchieved);

	// Plurality runoff trigger test.
	const FCountyElectionTallyResult Plur = UCountyJusticeAndElectionsSubsystem::TallyPlurality(Cands, Ballots, 101, true);
	TestTrue(TEXT("No majority triggers runoff"), Plur.bRunoffRequired);
	TestEqual(TEXT("Top 2 advance"), Plur.WinnerCandidateId, 1);
	TestEqual(TEXT("Runner up is 2"), Plur.RunnerUpCandidateId, 2);

	// Full subsystem cycle across 8 districts.
	UCountyJusticeAndElectionsSubsystem* Sub = MakeJusticeSubsystemForTest();
	TestEqual(TEXT("8 default districts seeded"), Sub->GetDistrictProfiles().Num(), 8);
	const int32 ElecId = Sub->ScheduleElection(ECountyElectionOffice::Mayor, ECountyElectionTallyMode::Plurality, 1000, 2000, 9000, 777);
	TMap<ECountyElectionPolicyAxis, float> PlatA;
	PlatA.Add(ECountyElectionPolicyAxis::BusinessGrowth, 0.8f);
	PlatA.Add(ECountyElectionPolicyAxis::TaxPolicy, 0.4f);
	TMap<ECountyElectionPolicyAxis, float> PlatB;
	PlatB.Add(ECountyElectionPolicyAxis::GreenEnergy, 0.7f);
	PlatB.Add(ECountyElectionPolicyAxis::SocialServices, 0.6f);

	FString Rej;
	const int32 CandA = Sub->FileCandidate(ElecId, TEXT("PLY_A"), TEXT("Jordan Lee"), TEXT("Growth Slate"), ECountyElectionDistrict::HeartlandMall, 120, false, 25000, PlatA, TEXT("Jobs First"), Rej);
	const int32 CandB = Sub->FileCandidate(ElecId, TEXT("PLY_B"), TEXT("Sam Rivera"), TEXT("Green Slate"), ECountyElectionDistrict::CivicCenter, 120, false, 25000, PlatB, TEXT("Clean County"), Rej);
	TestTrue(TEXT("Candidates filed cleanly"), CandA > 0 && CandB > 0);
	TestTrue(TEXT("Donation recorded"), Sub->RecordCampaignDonation(CandA, TEXT("DONOR_1"), 100000));
	TestTrue(TEXT("Rally hosted"), Sub->HostCampaignRally(CandA, ECountyElectionDistrict::HeartlandMall, 50000, 0.85f));
	int32 DebateWinner = 0;
	TestTrue(TEXT("Debate executed"), Sub->RunCandidateDebate(ElecId, 555, DebateWinner));
	TestTrue(TEXT("Voting opened"), Sub->OpenElectionVoting(ElecId));
	const int32 Cast = Sub->SimulateDistrictVotes(ElecId, 0.65f);
	TestTrue(TEXT("Simulated district votes cast"), Cast > 50);

	// Duplicate voter revises instead of multiplying ballots.
	FCountyElectionContest ContestBefore;
	Sub->GetElection(ElecId, ContestBefore);
	const int32 CountBefore = ContestBefore.Ballots.Num();
	TArray<int32> Pref; Pref.Add(CandA);
	TestTrue(TEXT("Human casts ballot"), Sub->CastBallot(ElecId, TEXT("HUMAN_1"), ECountyElectionDistrict::OldTown, Pref));
	TestTrue(TEXT("Human revises ballot"), Sub->CastBallot(ElecId, TEXT("HUMAN_1"), ECountyElectionDistrict::OldTown, Pref));
	FCountyElectionContest ContestAfter;
	Sub->GetElection(ElecId, ContestAfter);
	TestEqual(TEXT("Ballot count increments by exactly 1"), ContestAfter.Ballots.Num(), CountBefore + 1);

	FCountyElectionTallyResult Res;
	TestTrue(TEXT("Election certifies"), Sub->CertifyOrAdvanceElection(ElecId, Res));
	if (Res.bRunoffRequired)
	{
		TestTrue(TEXT("Runoff resolves cleanly"), Sub->ResolveRunoffElection(ElecId, 0.65f, Res));
	}
	TestTrue(TEXT("Winner elected"), Res.WinnerCandidateId == CandA || Res.WinnerCandidateId == CandB);
	return true;
}

// ----------------------------------------------------------------------------
// 9. Legislation Veto, Supermajority Override & Impeachment Petitions
// ----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyJusticeLegislationPetitionsTest,
	"EnterpriseCounty.Wave6.Justice.LegislationAndPetitions",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyJusticeLegislationPetitionsTest::RunTest(const FString& Parameters)
{
	UCountyJusticeAndElectionsSubsystem* Sub = MakeJusticeSubsystemForTest();
	FString Msg;

	// Retroactive bill must fail validation.
	const int32 BadBill = Sub->DraftOrdinanceBill(TEXT("Retro Tax"), TEXT("Illegal"), ECountyOrdinanceType::SalesTax, TEXT("COUNCIL_1"), 700, true, false);
	TestFalse(TEXT("Retroactive bill rejected"), Sub->ValidateOrdinanceBill(BadBill, Msg));

	// Valid ordinance passes council, gets vetoed by Mayor, overridden by 3-0 council, and enacted.
	const int32 GoodBill = Sub->DraftOrdinanceBill(TEXT("Green Subsidy Boost"), TEXT("Solar rebates"), ECountyOrdinanceType::GreenEnergySubsidy, TEXT("COUNCIL_1"), 7500000);
	TestTrue(TEXT("Valid bill passes validation"), Sub->ValidateOrdinanceBill(GoodBill, Msg));
	TestTrue(TEXT("Public comment opens"), Sub->AdvanceBillToPublicComment(GoodBill));
	TestTrue(TEXT("Citizen comments"), Sub->RecordPublicComment(GoodBill, TEXT("CIT_1"), TEXT("Supports local installers")));
	TestTrue(TEXT("Council vote opens"), Sub->OpenBillForCouncilVote(GoodBill));
	Sub->CastCouncilVote(GoodBill, ECountyElectionOffice::CouncilDistrict1, true);
	Sub->CastCouncilVote(GoodBill, ECountyElectionOffice::CouncilDistrict2, true);
	Sub->CastCouncilVote(GoodBill, ECountyElectionOffice::CouncilDistrict3, false);
	TestTrue(TEXT("Bill passes council 2-1"), Sub->FinalizeCouncilVote(GoodBill));
	TestTrue(TEXT("Mayor vetoes bill"), Sub->ExecutiveSignOrVetoBill(GoodBill, false, TEXT("Fiscal concern")));

	TMap<ECountyElectionOffice, bool> OverrideVotes;
	OverrideVotes.Add(ECountyElectionOffice::CouncilDistrict1, true);
	OverrideVotes.Add(ECountyElectionOffice::CouncilDistrict2, true);
	OverrideVotes.Add(ECountyElectionOffice::CouncilDistrict3, true);
	TestTrue(TEXT("Supermajority overrides veto"), Sub->AttemptCouncilVetoOverride(GoodBill, OverrideVotes));
	TestTrue(TEXT("Overridden bill enacted"), Sub->PublishAndEnactBill(GoodBill));
	TestEqual(TEXT("Policy updated to new subsidy"), Sub->GetActivePolicy().GreenEnergySubsidyCents, 7500000LL);

	// Impeachment petition threshold & removal spawns interim official + special election.
	TestEqual(TEXT("Petition threshold formula"), UCountyJusticeAndElectionsSubsystem::ComputePetitionThreshold(15), 3);
	const int32 PetId = Sub->SubmitPetition(ECountyElectionPetitionType::ImpeachmentInquiry, ECountyElectionOffice::Sheriff, TEXT("Remove Sheriff"), TEXT("Misconduct"), TEXT("CIT_A"), 10);
	TestTrue(TEXT("Second signature"), Sub->SignPetition(PetId, TEXT("CIT_B")));
	int32 SpecialElecId = 0;
	TestTrue(TEXT("Impeachment removes official and schedules special election"), Sub->ResolveImpeachmentOrRecall(PetId, 3, false, SpecialElecId));
	TestTrue(TEXT("Special election created"), SpecialElecId > 0);
	FCountyElectionOfficeHolder Holder;
	Sub->GetOfficeHolder(ECountyElectionOffice::Sheriff, Holder);
	TestTrue(TEXT("Interim NPC appointed"), Holder.bInterimAppointment);
	return true;
}

// ----------------------------------------------------------------------------
// 10. Prison Intake, Schedule, Jobs, Commissary & Contraband
// ----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyPrisonJobsCommissaryTest,
	"EnterpriseCounty.Wave6.Justice.PrisonJobsCommissaryContraband",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyPrisonJobsCommissaryTest::RunTest(const FString& Parameters)
{
	FCountyPrisonSimulation Sim;
	TestEqual(TEXT("06:30 is LightsOn"), FCountyPrisonSimulation::GetSchedulePhaseForHour(6.5f), ECountyPrisonSchedulePhase::LightsOn);
	TestEqual(TEXT("09:00 is Yard"), FCountyPrisonSimulation::GetSchedulePhaseForHour(9.0f), ECountyPrisonSchedulePhase::Yard);
	TestEqual(TEXT("11:00 is WorkDetail"), FCountyPrisonSimulation::GetSchedulePhaseForHour(11.0f), ECountyPrisonSchedulePhase::WorkDetail);
	TestEqual(TEXT("15:00 is Education"), FCountyPrisonSimulation::GetSchedulePhaseForHour(15.0f), ECountyPrisonSchedulePhase::Education);
	TestEqual(TEXT("22:00 is LockDown"), FCountyPrisonSimulation::GetSchedulePhaseForHour(22.0f), ECountyPrisonSchedulePhase::LockDown);

	TArray<FCountyPrisonEscrowedProperty> Props;
	FCountyPrisonEscrowedProperty Watch;
	Watch.ItemId = TEXT("PROP-WATCH");
	Watch.ItemName = TEXT("Steel Wristwatch");
	Watch.Quantity = 1;
	Props.Add(Watch);

	const int32 CustodyId = Sim.AdmitInmate(10, TEXT("INM_1"), TEXT("Alex Mercer"), 20, 40, false, 0, 50000, Props, true);
	TestTrue(TEXT("Intake completes"), Sim.CompleteFullIntakePipeline(CustodyId));
	TestTrue(TEXT("Assign Laundry job"), Sim.AssignJob(CustodyId, ECountyPrisonJob::Laundry));
	const int64 Pay = Sim.CompleteJobShift(CustodyId, 1.0f);
	TestEqual(TEXT("Laundry shift pays 1250 commissary cents"), Pay, 1250LL);

	FString BuyReason;
	TestTrue(TEXT("Buy Ramen from commissary"), Sim.PurchaseCommissaryItem(CustodyId, TEXT("COM-RAMEN"), 2, BuyReason));
	TestFalse(TEXT("Insufficient balance rejected"), Sim.PurchaseCommissaryItem(CustodyId, TEXT("COM-SHOES"), 1, BuyReason));

	// Contraband search confiscates planted items.
	TestTrue(TEXT("Plant contraband"), Sim.PlantContrabandForTesting(CustodyId, TEXT("CB-BREACH")));
	TArray<FCountyPrisonContrabandRecord> Found;
	const int32 ConfCount = Sim.RunContrabandSearch(CustodyId, TEXT("GUARD_1"), 12345, 1.0f, Found);
	TestEqual(TEXT("Thorough search confiscates contraband"), ConfCount, 1);
	TestEqual(TEXT("Contraband log updated"), Sim.GetContrabandLog().Num(), 1);
	return true;
}

// ----------------------------------------------------------------------------
// 11. Prison Dual-Clock, Good Behavior, Parole, Escape & Idempotent Release
// ----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyPrisonParoleEscapeReleaseTest,
	"EnterpriseCounty.Wave6.Justice.PrisonDualClockParoleEscapeRelease",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyPrisonParoleEscapeReleaseTest::RunTest(const FString& Parameters)
{
	FCountyPrisonSimulation Sim;
	const int64 StartClock = Sim.GetSimClockSeconds();
	TArray<FCountyPrisonEscrowedProperty> Props;
	FCountyPrisonEscrowedProperty Keys;
	Keys.ItemId = TEXT("PROP-KEYS");
	Keys.ItemName = TEXT("Car Keys");
	Props.Add(Keys);

	const int32 CustodyId = Sim.AdmitInmate(22, TEXT("INM_2"), TEXT("Taylor Cole"), 10, 20, false, 0, 25000, Props, true);
	Sim.CompleteFullIntakePipeline(CustodyId);

	// Offline calendar advances ONLY calendar clock, not active clock (PRISON-02).
	Sim.AdvanceCustodyClock(CustodyId, 3 * 86400, 3600, false);
	FCountyPrisonInmateRecord Rec;
	Sim.GetInmate(CustodyId, Rec);
	TestEqual(TEXT("Offline adds calendar seconds"), Rec.ServedCalendarSeconds, 3LL * 86400LL);
	TestEqual(TEXT("Offline adds ZERO active seconds"), Rec.ServedActiveSeconds, 0LL);

	// Good behavior reduces sentence.
	const int64 Reduction = Sim.ApplyGoodBehaviorDay(CustodyId, true);
	TestTrue(TEXT("Clean day grants good-behavior reduction"), Reduction > 0);
	Sim.AssignJob(CustodyId, ECountyPrisonJob::Library);
	for (int32 i = 0; i < 6; ++i)
	{
		Sim.CompleteJobShift(CustodyId, 1.0f);
		Sim.AttendEducationClass(CustodyId);
		Sim.ApplyGoodBehaviorDay(CustodyId, true);
	}

	// Escape success pauses dual-clock; return resumes custody.
	bool bEscaped = false;
	for (int64 Seed = 1; Seed < 40; ++Seed)
	{
		Sim.SetSimClockSeconds(Sim.GetSimClockSeconds() + 2000);
		const FCountyPrisonEscapeAttemptResult Esc = Sim.AttemptAbstractEscapeChallenge(CustodyId, 1.0f, Seed);
		if (Esc.bSucceeded)
		{
			bEscaped = true;
			break;
		}
	}
	TestTrue(TEXT("Abstract escape challenge succeeds deterministically"), bEscaped);
	TestFalse(TEXT("Clock cannot advance while escaped"), Sim.AdvanceCustodyClock(CustodyId, 86400, 3600, true));
	TestTrue(TEXT("Voluntary surrender restores active custody"), Sim.ReturnEscapedInmateToCustody(CustodyId, true));

	// Parole eligibility & hearing.
	Sim.AdvanceCustodyClock(CustodyId, 4 * 86400, 20 * 3600, true);
	Sim.SetSimClockSeconds(StartClock + 9 * 86400);
	TestTrue(TEXT("Eligible for parole after serving threshold"), Sim.IsEligibleForParole(CustodyId));
	const FCountyPrisonParoleHearingResult ParoleRes = Sim.ConductParoleHearing(CustodyId, 42);
	TestEqual(TEXT("Model inmate granted parole"), ParoleRes.Decision, ECountyPrisonParoleDecision::Granted);

	// Release clearance pipeline returns escrow strictly once (idempotency).
	const FCountyPrisonReleaseReceipt FirstRel = Sim.ExecuteReleasePipeline(CustodyId, true);
	TestTrue(TEXT("First release succeeds"), FirstRel.bReleasedNow);
	TestEqual(TEXT("Escrow cash returned once"), FirstRel.ReturnedEscrowCashCents, 25000LL);
	TestEqual(TEXT("Property items returned once"), FirstRel.ReturnedPropertyItemCount, 1);

	const FCountyPrisonReleaseReceipt SecondRel = Sim.ExecuteReleasePipeline(CustodyId, true);
	TestFalse(TEXT("Duplicate release blocked"), SecondRel.bReleasedNow);
	TestTrue(TEXT("Already released flag true"), SecondRel.bAlreadyReleased);
	TestEqual(TEXT("Duplicate release returns zero cash"), SecondRel.ReturnedEscrowCashCents, 0LL);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
