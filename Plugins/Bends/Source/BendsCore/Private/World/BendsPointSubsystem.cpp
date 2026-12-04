// Copyright 2022 wevet works All Rights Reserved.

#include "World/BendsPointSubsystem.h"
#include "World/BendsPoint.h"
#include "BendsCore.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(BendsPointSubsystem)

void UBendsPointSubsystem::RegisterPoint(ABendsPoint* Point)
{
	if (!Point || !Point->GetPointTag().IsValid())
	{
		UE_LOG(LogBends, Warning, TEXT("RegisterPoint: %s has no PointTag."), *GetNameSafe(Point));
		return;
	}

	const TWeakObjectPtr<ABendsPoint>* Existing = Points.Find(Point->GetPointTag());
	if (Existing && Existing->IsValid() && Existing->Get() != Point)
	{
		UE_LOG(LogBends, Warning, TEXT("RegisterPoint: %s is duplicated (%s, %s)."),
			*Point->GetPointTag().ToString(), *GetNameSafe(Existing->Get()), *GetNameSafe(Point));
	}
	Points.Add(Point->GetPointTag(), Point);
}

void UBendsPointSubsystem::UnregisterPoint(ABendsPoint* Point)
{
	if (!Point)
	{
		return;
	}

	const TWeakObjectPtr<ABendsPoint>* Existing = Points.Find(Point->GetPointTag());
	if (Existing && Existing->Get() == Point)
	{
		Points.Remove(Point->GetPointTag());
	}
}

ABendsPoint* UBendsPointSubsystem::FindPoint(const FGameplayTag& PointTag) const
{
	const TWeakObjectPtr<ABendsPoint>* Found = Points.Find(PointTag);
	return Found ? Found->Get() : nullptr;
}

void UBendsPointSubsystem::GetPointsInSection(const FGameplayTag& SectionTag, TArray<ABendsPoint*>& OutPoints) const
{
	for (const TPair<FGameplayTag, TWeakObjectPtr<ABendsPoint>>& Pair : Points)
	{
		ABendsPoint* Point = Pair.Value.Get();
		if (Point && Point->GetSectionTag() == SectionTag)
		{
			OutPoints.Add(Point);
		}
	}
}

