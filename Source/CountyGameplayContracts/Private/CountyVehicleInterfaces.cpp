#include "CountyGameplayContracts/CountyVehicleInterfaces.h"

namespace CountyVehicleFit
{
	bool IsOrderedBounds(const FVector& Minimum, const FVector& Maximum)
	{
		return !Minimum.ContainsNaN() && !Maximum.ContainsNaN()
			&& Minimum.X < Maximum.X && Minimum.Y < Maximum.Y && Minimum.Z < Maximum.Z;
	}

	bool Contains(const FVector& Point, const FVector& Minimum, const FVector& Maximum)
	{
		return Point.X >= Minimum.X && Point.X <= Maximum.X
			&& Point.Y >= Minimum.Y && Point.Y <= Maximum.Y
			&& Point.Z >= Minimum.Z && Point.Z <= Maximum.Z;
	}

	bool IsAdjustmentRange(const FVector& Minimum, const FVector& Maximum)
	{
		return !Minimum.ContainsNaN() && !Maximum.ContainsNaN()
			&& Minimum.X <= Maximum.X && Minimum.Y <= Maximum.Y && Minimum.Z <= Maximum.Z;
	}

	TArray<float> SampleAdjustmentAxis(const float Minimum, const float Maximum)
	{
		TArray<float> Values;
		const int32 Steps = FMath::Max(1, FMath::CeilToInt((Maximum - Minimum) / 5.0f));
	for (int32 Index = 0; Index <= Steps; ++Index)
	{
		Values.Add(FMath::Lerp(Minimum, Maximum, static_cast<float>(Index) / static_cast<float>(Steps)));
	}
	return Values;
	}

	TArray<FVector> SampleAdjustmentRange(const FVector& Minimum, const FVector& Maximum)
	{
		const TArray<float> XValues = SampleAdjustmentAxis(Minimum.X, Maximum.X);
		const TArray<float> YValues = SampleAdjustmentAxis(Minimum.Y, Maximum.Y);
		const TArray<float> ZValues = SampleAdjustmentAxis(Minimum.Z, Maximum.Z);
		TArray<FVector> Values;
		Values.Reserve(XValues.Num() * YValues.Num() * ZValues.Num());
		for (const float X : XValues)
		{
			for (const float Y : YValues)
			{
				for (const float Z : ZValues)
				{
					Values.Emplace(X, Y, Z);
				}
			}
		}
		return Values;
	}

	float ClearanceToBounds(const FVector& Point, const FVector& Minimum, const FVector& Maximum)
	{
		return FMath::Min(
			FMath::Min(Point.X - Minimum.X, Maximum.X - Point.X),
			FMath::Min(FMath::Min(Point.Y - Minimum.Y, Maximum.Y - Point.Y),
				FMath::Min(Point.Z - Minimum.Z, Maximum.Z - Point.Z)));
	}
}

FCountyVehicleCockpitFitReport FCountyVehicleCockpitLayout::EvaluateFit(
	const FCountyCharacterVehicleFitMetrics& Character) const
{
	FCountyVehicleCockpitFitReport Report;
	Report.bProfileValid = CountyVehicleFit::IsOrderedBounds(CabinMinimum, CabinMaximum)
		&& CountyVehicleFit::IsOrderedBounds(FootwellMinimum, FootwellMaximum)
		&& CountyVehicleFit::IsOrderedBounds(DriverLegsMinimum, DriverLegsMaximum)
		&& CountyVehicleFit::IsAdjustmentRange(SeatAdjustmentMinimum, SeatAdjustmentMaximum)
		&& CountyVehicleFit::IsAdjustmentRange(PedalAdjustmentMinimum, PedalAdjustmentMaximum)
		&& SteeringWheelOutsideDiameterCm >= 15.0f && SteeringWheelOutsideDiameterCm <= 50.0f
		&& MinimumSteeringReachFraction >= 0.2f && MinimumSteeringReachFraction <= 0.85f
		&& MaximumSteeringReachFraction > MinimumSteeringReachFraction && MaximumSteeringReachFraction <= 1.0f
		&& !DriverSeatTransform.ContainsNaN() && !SteeringWheelTransform.ContainsNaN()
		&& DriverSeatTransform.GetScale3D().Equals(FVector::OneVector, KINDA_SMALL_NUMBER)
		&& SteeringWheelTransform.GetScale3D().Equals(FVector::OneVector, KINDA_SMALL_NUMBER)
		&& !PelvisContact.ContainsNaN() && !LeftPedalContact.ContainsNaN() && !RightPedalContact.ContainsNaN()
		&& Character.StandingHeightCm > 0.0f && Character.SeatedHeadAbovePelvisCm > 0.0f
		&& Character.ShoulderWidthCm > 0.0f && Character.HipWidthCm > 0.0f && Character.UpperArmLengthCm > 0.0f
		&& Character.ForearmLengthCm > 0.0f && Character.ThighLengthCm > 0.0f
		&& Character.LowerLegLengthCm > 0.0f && Character.FootLengthCm > 0.0f;
	if (!Report.bProfileValid)
	{
		Report.Findings.Add(FText::FromString(TEXT("Cockpit anchors, bounds, or wheel diameter are invalid.")));
		return Report;
	}

	const float MaximumLegReachCm = Character.ThighLengthCm + Character.LowerLegLengthCm - 6.0f;
	const float MinimumLegReachCm = FMath::Abs(Character.ThighLengthCm - Character.LowerLegLengthCm) + 5.0f;
	const float MinimumArmReachCm = (Character.UpperArmLengthCm + Character.ForearmLengthCm) * MinimumSteeringReachFraction;
	const float MaximumArmReachCm = (Character.UpperArmLengthCm + Character.ForearmLengthCm) * MaximumSteeringReachFraction;
	const TArray<FVector> SeatAdjustments = CountyVehicleFit::SampleAdjustmentRange(SeatAdjustmentMinimum, SeatAdjustmentMaximum);
	const TArray<FVector> PedalAdjustments = CountyVehicleFit::SampleAdjustmentRange(PedalAdjustmentMinimum, PedalAdjustmentMaximum);
	float BestAdjustmentCost = TNumericLimits<float>::Max();
	bool bFoundNonSteeringFit = false;
	bool bFoundMinimumSteeringReach = false;
	bool bFoundMaximumSteeringReach = false;
	for (const FVector& SeatAdjustment : SeatAdjustments)
	{
		const FVector SeatLocalPelvis = PelvisContact + SeatAdjustment;
		const FVector AdjustedPelvis = DriverSeatTransform.TransformPosition(SeatLocalPelvis);
		const FQuat SeatRotation = DriverSeatTransform.GetRotation();
		const FVector SeatUp = SeatRotation.RotateVector(FVector::UpVector);
		const FVector SeatSide = SeatRotation.RotateVector(FVector::RightVector);
		const FVector SeatAdjustmentInCockpit = DriverSeatTransform.TransformVectorNoScale(SeatAdjustment);
		const FVector HeadPoint = AdjustedPelvis + SeatUp * Character.SeatedHeadAbovePelvisCm;
		const float HeadMargin = CountyVehicleFit::ClearanceToBounds(HeadPoint, CabinMinimum, CabinMaximum);
		const bool bHeadFits = HeadMargin >= 5.0f;
		const FVector ShoulderPoint = AdjustedPelvis + SeatUp * Character.ShoulderAbovePelvisCm;
		const float ShoulderHalfWidthCm = Character.ShoulderWidthCm * 0.5f;
		const FVector LeftShoulderPoint = ShoulderPoint - SeatSide * ShoulderHalfWidthCm;
		const FVector RightShoulderPoint = ShoulderPoint + SeatSide * ShoulderHalfWidthCm;
		const float ShoulderClearance = FMath::Min(
			CountyVehicleFit::ClearanceToBounds(LeftShoulderPoint, CabinMinimum, CabinMaximum),
			CountyVehicleFit::ClearanceToBounds(RightShoulderPoint, CabinMinimum, CabinMaximum));
		const bool bShouldersFit = ShoulderClearance >= 3.0f
			&& CountyVehicleFit::Contains(LeftShoulderPoint, CabinMinimum, CabinMaximum)
			&& CountyVehicleFit::Contains(RightShoulderPoint, CabinMinimum, CabinMaximum);
		const float HipHalfWidthCm = Character.HipWidthCm * 0.5f;
		const FVector LeftHipPoint = AdjustedPelvis - SeatSide * HipHalfWidthCm;
		const FVector RightHipPoint = AdjustedPelvis + SeatSide * HipHalfWidthCm;
		const float HipClearance = FMath::Min(
			CountyVehicleFit::ClearanceToBounds(LeftHipPoint, CabinMinimum, CabinMaximum),
			CountyVehicleFit::ClearanceToBounds(RightHipPoint, CabinMinimum, CabinMaximum));
		const bool bHipsFit = HipClearance >= 3.0f
			&& CountyVehicleFit::Contains(LeftHipPoint, CabinMinimum, CabinMaximum)
			&& CountyVehicleFit::Contains(RightHipPoint, CabinMinimum, CabinMaximum);
		const bool bPelvisFits = CountyVehicleFit::Contains(AdjustedPelvis, CabinMinimum, CabinMaximum);
		const FVector LeftHandPoint = SteeringWheelTransform.TransformPosition(LeftHandContact);
		const FVector RightHandPoint = SteeringWheelTransform.TransformPosition(RightHandContact);
		const FVector LeftElbowPoint = LeftElbowPole + SeatAdjustmentInCockpit;
		const FVector RightElbowPoint = RightElbowPole + SeatAdjustmentInCockpit;
		const bool bUpperBodyTargetsFit = CountyVehicleFit::Contains(LeftHandPoint, CabinMinimum, CabinMaximum)
			&& CountyVehicleFit::Contains(RightHandPoint, CabinMinimum, CabinMaximum)
			&& CountyVehicleFit::Contains(LeftElbowPoint, CabinMinimum, CabinMaximum)
			&& CountyVehicleFit::Contains(RightElbowPoint, CabinMinimum, CabinMaximum);
		const float LeftArmReachCm = FVector::Distance(LeftShoulderPoint, LeftHandPoint);
		const float RightArmReachCm = FVector::Distance(RightShoulderPoint, RightHandPoint);
		const float MinimumArmMargin = FMath::Min(LeftArmReachCm, RightArmReachCm) - MinimumArmReachCm;
		const float MaximumArmMargin = MaximumArmReachCm - FMath::Max(LeftArmReachCm, RightArmReachCm);
		for (const FVector& PedalAdjustment : PedalAdjustments)
		{
			const FVector AdjustedLeftPedal = LeftPedalContact + PedalAdjustment;
			const FVector AdjustedRightPedal = RightPedalContact + PedalAdjustment;
			const float LeftLegDistance = FVector::Distance(AdjustedPelvis, AdjustedLeftPedal);
			const float RightLegDistance = FVector::Distance(AdjustedPelvis, AdjustedRightPedal);
			const float LegMargin = MaximumLegReachCm - FMath::Max(LeftLegDistance, RightLegDistance);
			const FVector LeftFootTip = AdjustedLeftPedal + LeftPedalContactRotation.RotateVector(FVector(Character.FootLengthCm * 0.5f, 0.0f, 0.0f));
			const FVector RightFootTip = AdjustedRightPedal + RightPedalContactRotation.RotateVector(FVector(Character.FootLengthCm * 0.5f, 0.0f, 0.0f));
			const FVector AdjustedLeftKneePole = LeftKneePole + PedalAdjustment;
			const FVector AdjustedRightKneePole = RightKneePole + PedalAdjustment;
			const bool bLegsFit = LegMargin >= 0.0f && FMath::Min(LeftLegDistance, RightLegDistance) >= MinimumLegReachCm
				&& CountyVehicleFit::Contains(AdjustedPelvis, CabinMinimum, CabinMaximum)
				&& CountyVehicleFit::Contains(AdjustedLeftKneePole, DriverLegsMinimum, DriverLegsMaximum)
				&& CountyVehicleFit::Contains(AdjustedRightKneePole, DriverLegsMinimum, DriverLegsMaximum)
				&& CountyVehicleFit::Contains(AdjustedLeftPedal, FootwellMinimum, FootwellMaximum)
				&& CountyVehicleFit::Contains(AdjustedRightPedal, FootwellMinimum, FootwellMaximum)
				&& CountyVehicleFit::Contains(LeftFootTip, FootwellMinimum, FootwellMaximum)
				&& CountyVehicleFit::Contains(RightFootTip, FootwellMinimum, FootwellMaximum)
				&& CountyVehicleFit::Contains(AdjustedLeftPedal, DriverLegsMinimum, DriverLegsMaximum)
				&& CountyVehicleFit::Contains(AdjustedRightPedal, DriverLegsMinimum, DriverLegsMaximum);
			const bool bCockpitClearanceFits = bHeadFits && bShouldersFit && bHipsFit && bPelvisFits
				&& bLegsFit && bUpperBodyTargetsFit;
			if (bCockpitClearanceFits)
			{
				bFoundNonSteeringFit = true;
				bFoundMinimumSteeringReach |= MinimumArmMargin >= 0.0f;
				bFoundMaximumSteeringReach |= MaximumArmMargin >= 0.0f;
			}
			if (!bHeadFits || !bShouldersFit || !bHipsFit || !bPelvisFits || !bLegsFit
				|| !bUpperBodyTargetsFit || MinimumArmMargin < 0.0f || MaximumArmMargin < 0.0f)
			{
				continue;
			}

			const float AdjustmentCost = SeatAdjustment.Size() + PedalAdjustment.Size();
			if (AdjustmentCost < BestAdjustmentCost)
			{
				BestAdjustmentCost = AdjustmentCost;
				Report.RecommendedSeatAdjustment = SeatAdjustment;
				Report.RecommendedPedalAdjustment = PedalAdjustment;
				Report.HeadClearanceMarginCm = HeadMargin;
				Report.ShoulderClearanceCm = ShoulderClearance;
				Report.HipClearanceCm = HipClearance;
				Report.MaximumLegReachMarginCm = LegMargin;
				Report.MaximumArmReachMarginCm = MaximumArmMargin;
				Report.MinimumArmReachMarginCm = MinimumArmMargin;
			}
		}
	}

	Report.bHeadClearanceValid = BestAdjustmentCost < TNumericLimits<float>::Max();
	Report.bShoulderClearanceValid = Report.bHeadClearanceValid;
	Report.bHipClearanceValid = Report.bHeadClearanceValid;
	Report.bPedalReachValid = Report.bHeadClearanceValid;
	Report.bSteeringReachValid = Report.bHeadClearanceValid
		|| (bFoundNonSteeringFit && bFoundMinimumSteeringReach && bFoundMaximumSteeringReach);
	if (!Report.bHeadClearanceValid)
	{
		Report.Findings.Add(FText::FromString(TEXT("No seat/pedal setting within authored adjustment limits fits head, shoulder, hip, knee, footwell, elbow, hand, and limb-reach envelopes.")));
	}

	if (Report.Findings.IsEmpty())
	{
		Report.Findings.Add(FText::FromString(TEXT("A seat and pedal setting within the authored ranges meets the cockpit screening dimensions.")));
	}
	return Report;
}
