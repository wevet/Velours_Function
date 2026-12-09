// Copyright 2022 wevet works All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Episode/BendsSectionId.h"
#include "BendsProgressTypes.generated.h"

/**
 * Progress to be saved. Created by UBendsProgressSubsystem and stored in the game's SaveGame.
 * Only the state at the checkpoint is saved (flags set after the checkpoint are not saved).
 */
USTRUCT(BlueprintType)
struct BENDSCORE_API FBendsProgressSnapshot
{
	GENERATED_BODY()

	// 今のデータの形のバージョン
	static constexpr int32 CurrentVersion = 2;

	// データの形を変えたときに、古いセーブを判別するため
	UPROPERTY(SaveGame)
	int32 Version = CurrentVersion;

	// チェックポイントの時点のフラグ
	UPROPERTY(SaveGame)
	TMap<FGameplayTag, int32> Flags;

	// 再開するエピソード
	UPROPERTY(SaveGame)
	FGameplayTag CheckpointEpisode;

	// 再開するセクション（Start、PhaseN、End）
	UPROPERTY(SaveGame)
	FBendsSectionId CheckpointSection;

	// 再開する行（PR_030 など）。None ならセクションの最初の行から
	UPROPERTY(SaveGame)
	FName CheckpointBeat;

	// 終わったエピソード
	UPROPERTY(SaveGame)
	FGameplayTagContainer CompletedEpisodes;

	bool HasCheckpoint() const
	{
		return CheckpointEpisode.IsValid() && CheckpointSection.IsValid();
	}
};

