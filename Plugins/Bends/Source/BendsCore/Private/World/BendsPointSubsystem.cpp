// Copyright 2022 wevet works All Rights Reserved.

#include "World/BendsPointSubsystem.h"
#include "World/BendsPoint.h"
#include "BendsCore.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(BendsPointSubsystem)

FBendsPointKey UBendsPointSubsystem::MakeKey(const ABendsPoint* Point)
{
	FBendsPointKey Key;
	Key.Episode = Point->GetEpisodeTag();
	Key.Section = Point->GetSection();
	Key.Index = Point->GetPointIndex();
	return Key;
}

void UBendsPointSubsystem::RegisterPoint(ABendsPoint* Point)
{
	if (!Point || !Point->GetEpisodeTag().IsValid() || !Point->GetSection().IsValid())
	{
		UE_LOG(LogBends, Warning, TEXT("RegisterPoint: %s has no Episode or Section."), *GetNameSafe(Point));
		return;
	}

	const FBendsPointKey Key = MakeKey(Point);
	const TWeakObjectPtr<ABendsPoint>* Existing = Points.Find(Key);
	if (Existing && Existing->IsValid() && Existing->Get() != Point)
	{
		UE_LOG(LogBends, Warning, TEXT("RegisterPoint: %s %s #%d is duplicated (%s, %s)."),
			*Key.Episode.ToString(), *Key.Section.ToString(), Key.Index,
			*GetNameSafe(Existing->Get()), *GetNameSafe(Point));
	}
	Points.Add(Key, Point);
}

void UBendsPointSubsystem::UnregisterPoint(ABendsPoint* Point)
{
	if (!Point)
	{
		return;
	}

	// ìØÇ∂åÆÇ≈ï ÇÃínì_Ç™ìoò^ÇµíºÇ≥ÇÍÇƒÇ¢ÇΩÇÁÅAÇªÇøÇÁÇÕè¡Ç≥Ç»Ç¢
	const FBendsPointKey Key = MakeKey(Point);
	const TWeakObjectPtr<ABendsPoint>* Existing = Points.Find(Key);
	if (Existing && Existing->Get() == Point)
	{
		Points.Remove(Key);
	}
}

ABendsPoint* UBendsPointSubsystem::FindPoint(const FGameplayTag& Episode, const FBendsSectionId& Section, int32 Index) const
{
	FBendsPointKey Key;
	Key.Episode = Episode;
	Key.Section = Section;
	Key.Index = Index;

	if (const TWeakObjectPtr<ABendsPoint>* Found = Points.Find(Key))
	{
		if (ABendsPoint* Point = Found->Get())
		{
			return Point;
		}
	}

	if (Index != 0)
	{
		UE_LOG(LogBends, Warning, TEXT("FindPoint: %s %s #%d not found. Using #0."),
			*Episode.ToString(), *Section.ToString(), Index);
		return FindPoint(Episode, Section, 0);
	}

	UE_LOG(LogBends, Warning, TEXT("FindPoint: %s %s has no point."), *Episode.ToString(), *Section.ToString());
	return nullptr;
}

void UBendsPointSubsystem::GetPointsInSection(const FGameplayTag& Episode, const FBendsSectionId& Section, TArray<ABendsPoint*>& OutPoints) const
{
	for (const TPair<FBendsPointKey, TWeakObjectPtr<ABendsPoint>>& Pair : Points)
	{
		ABendsPoint* Point = Pair.Value.Get();
		if (Point && Pair.Key.Episode == Episode && Pair.Key.Section == Section)
		{
			OutPoints.Add(Point);
		}
	}

	OutPoints.Sort([](const ABendsPoint& A, const ABendsPoint& B)
		{
			return A.GetPointIndex() < B.GetPointIndex();
		});
}

