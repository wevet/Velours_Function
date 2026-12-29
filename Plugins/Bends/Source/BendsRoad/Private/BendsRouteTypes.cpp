// Copyright 2022 wevet works All Rights Reserved.

#include "BendsRouteTypes.h"

void FBendsRoute::Reset()
{
	Spans.Reset();
	Points.Reset();
	PointDistances.Reset();
	Length = 0.f;
	Goal = FVector::ZeroVector;
}

FVector FBendsRoute::GetLocationAt(float Distance) const
{
	if (Points.Num() == 0)
	{
		return FVector::ZeroVector;
	}
	if (Distance <= PointDistances[0])
	{
		return Points[0];
	}

	for (int32 Index = 1; Index < Points.Num(); ++Index)
	{
		if (Distance <= PointDistances[Index])
		{
			const float Segment = PointDistances[Index] - PointDistances[Index - 1];
			const float Alpha = Segment > KINDA_SMALL_NUMBER ? (Distance - PointDistances[Index - 1]) / Segment : 0.f;
			return FMath::Lerp(Points[Index - 1], Points[Index], Alpha);
		}
	}
	return Points.Last();
}

float FBendsRoute::GetDistanceTo(const FVector& Location, float& OutRouteDistance) const
{
	OutRouteDistance = 0.f;
	if (Points.Num() < 2)
	{
		return TNumericLimits<float>::Max();
	}

	float BestSq = TNumericLimits<float>::Max();
	for (int32 Index = 1; Index < Points.Num(); ++Index)
	{
		const FVector Closest = FMath::ClosestPointOnSegment(Location, Points[Index - 1], Points[Index]);
		const float DistanceSq = FVector::DistSquared(Location, Closest);
		if (DistanceSq < BestSq)
		{
			BestSq = DistanceSq;
			OutRouteDistance = PointDistances[Index - 1] + FVector::Dist(Points[Index - 1], Closest);
		}
	}
	return FMath::Sqrt(BestSq);
}

