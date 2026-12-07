// Copyright 2022 wevet works All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "GameplayTagContainer.h"
#include "Episode/BendsSectionId.h"
#include "BendsPointSubsystem.generated.h"

class ABendsPoint;

struct FBendsPointKey
{
	FGameplayTag Episode;
	FBendsSectionId Section;
	int32 Index = 0;

	bool operator==(const FBendsPointKey& Other) const
	{
		return Episode == Other.Episode && Section == Other.Section && Index == Other.Index;
	}

	friend uint32 GetTypeHash(const FBendsPointKey& Key)
	{
		return HashCombine(HashCombine(GetTypeHash(Key.Episode), GetTypeHash(Key.Section)), ::GetTypeHash(Key.Index));
	}
};

/**
* A subsystem for searching for locations placed on a Level using tags. 
*/
UCLASS()
class BENDSCORE_API UBendsPointSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	void RegisterPoint(ABendsPoint* Point);
	void UnregisterPoint(ABendsPoint* Point);

	// 地点を探す。番号の地点がなければ 0 番を返す。0 番もなければ null
	ABendsPoint* FindPoint(const FGameplayTag& Episode, const FBendsSectionId& Section, int32 Index = 0) const;

	// セクションの地点をすべて、番号の順に返す
	void GetPointsInSection(const FGameplayTag& Episode, const FBendsSectionId& Section, TArray<ABendsPoint*>& OutPoints) const;

private:
	static FBendsPointKey MakeKey(const ABendsPoint* Point);

	TMap<FBendsPointKey, TWeakObjectPtr<ABendsPoint>> Points;
};

