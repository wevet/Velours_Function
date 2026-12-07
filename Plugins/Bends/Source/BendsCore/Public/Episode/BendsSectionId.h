// Copyright 2022 wevet works All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "BendsSectionId.generated.h"

/**
 * A section within an episode. The type (Start / Phase / End) and the phase number.
 * Written as “Start,” “Phase 2,” and “End.”
 */
USTRUCT(BlueprintType)
struct BENDSCORE_API FBendsSectionId
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Section", meta = (Categories = "Bends.Section"))
	FGameplayTag Kind;

	// フェーズの番号（1 から）。Start と End は 0
	UPROPERTY(EditAnywhere, Category = "Section", meta = (ClampMin = 0))
	int32 Number = 0;

	bool IsValid() const { return Kind.IsValid(); }
	bool IsPhase() const;

	FString ToString() const;

	// "Start"、"Phase2"、"End" を読む
	static bool Parse(const FString& Text, FBendsSectionId& Out);

	static FBendsSectionId MakeStart();
	static FBendsSectionId MakePhase(int32 InNumber);
	static FBendsSectionId MakeEnd();

	bool operator==(const FBendsSectionId& Other) const
	{
		return Kind == Other.Kind && Number == Other.Number;
	}

	friend uint32 GetTypeHash(const FBendsSectionId& Id)
	{
		return HashCombine(GetTypeHash(Id.Kind), ::GetTypeHash(Id.Number));
	}
};
