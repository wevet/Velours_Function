// Copyright 2022 wevet works All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "BendsSectionId.generated.h"

/**
 * エピソードの中のセクション。種類（Start / Phase / End）と、フェーズの番号。
 * 文字では "Start"、"Phase2"、"End" と書く。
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

	bool operator==(const FBendsSectionId& Other) const
	{
		return Kind == Other.Kind && Number == Other.Number;
	}

	friend uint32 GetTypeHash(const FBendsSectionId& Id)
	{
		return HashCombine(GetTypeHash(Id.Kind), ::GetTypeHash(Id.Number));
	}
};
