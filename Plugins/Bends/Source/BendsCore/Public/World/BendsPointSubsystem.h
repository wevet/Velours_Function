// Copyright 2022 wevet works All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "GameplayTagContainer.h"
#include "BendsPointSubsystem.generated.h"

class ABendsPoint;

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

	ABendsPoint* FindPoint(const FGameplayTag& PointTag) const;
	void GetPointsInSection(const FGameplayTag& SectionTag, TArray<ABendsPoint*>& OutPoints) const;

private:
	TMap<FGameplayTag, TWeakObjectPtr<ABendsPoint>> Points;
};

