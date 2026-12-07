// Copyright 2022 wevet works All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "BendsProgressTypes.generated.h"

/**
 * Progress to be saved. Created by UBendsProgressSubsystem and stored in the game's SaveGame.
 * Only the state at the checkpoint is saved (flags set after the checkpoint are not saved).
 */
USTRUCT(BlueprintType)
struct BENDSCORE_API FBendsProgressSnapshot
{
	GENERATED_BODY()

	// データの形を変えたときに、古いセーブを判別するため
	UPROPERTY(SaveGame)
	int32 Version = 1;

	// チェックポイントの時点のフラグ
	UPROPERTY(SaveGame)
	TMap<FGameplayTag, int32> Flags;

	// 再開するエピソードとフェーズ。どちらかが無効なら、再開できるチェックポイントはない
	UPROPERTY(SaveGame)
	FGameplayTag CheckpointEpisode;

	UPROPERTY(SaveGame)
	FGameplayTag CheckpointPhase;

	// 終わったエピソード
	UPROPERTY(SaveGame)
	FGameplayTagContainer CompletedEpisodes;

	bool HasCheckpoint() const 
	{
		return CheckpointEpisode.IsValid() && CheckpointPhase.IsValid(); 
	}
};

