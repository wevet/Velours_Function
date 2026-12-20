// Copyright 2022 wevet works All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Episode/BendsSectionId.h"
#include "World/BendsEnvironmentTypes.h"
#include "BendsProgressTypes.generated.h"

/**
* エピソードの状態（主にサブ）
*/
UENUM(BlueprintType)
enum class EBendsEpisodeState : uint8
{
	Locked,		// 条件を満たしていない、または同じ発生元のサブが途中
	Available,	// 始められる
	Playing,	// 今遊んでいる
	Held,		// 途中まで遊び、次のパートを待っている
	Completed,	// 完了
};

/**
* 途中のサブの記録
*/
USTRUCT(BlueprintType)
struct BENDSCORE_API FBendsEpisodeRecord
{
	GENERATED_BODY()

	UPROPERTY(SaveGame)
	EBendsEpisodeState State = EBendsEpisodeState::Held;

	// 次に遊ぶときに始めるセクションと行（行が None ならセクションの最初から）
	UPROPERTY(SaveGame)
	FBendsSectionId Section;

	UPROPERTY(SaveGame)
	FName Beat;
};

/**
 * Progress to be saved. Created by UBendsProgressSubsystem and stored in the game's SaveGame.
 * Only the state at the checkpoint is saved (flags set after the checkpoint are not saved).
 */
USTRUCT(BlueprintType)
struct BENDSCORE_API FBendsProgressSnapshot
{
	GENERATED_BODY()

	static constexpr int32 CurrentVersion = 5;

	UPROPERTY(SaveGame)
	int32 Version = CurrentVersion;

	// チェックポイントの時点のフラグ
	UPROPERTY(SaveGame)
	TMap<FGameplayTag, int32> Flags;

	// 本筋のチェックポイント
	UPROPERTY(SaveGame)
	FGameplayTag CheckpointEpisode;

	UPROPERTY(SaveGame)
	FBendsSectionId CheckpointSection;

	UPROPERTY(SaveGame)
	FName CheckpointBeat;

	// チェックポイントの行に入ったあとで保存したか（サブを始めたときなど）。true なら再開のときに FlagsEnter を書かない
	UPROPERTY(SaveGame)
	bool bCheckpointBeatEntered = false;

	// 途中のサブ（Playing と Held）。キーはエピソード
	UPROPERTY(SaveGame)
	TMap<FGameplayTag, FBendsEpisodeRecord> SubEpisodes;

	// 保存したときに遊んでいたサブ。再開すると、本筋を止めてこのサブから続ける
	UPROPERTY(SaveGame)
	FGameplayTag PlayingSubEpisode;

	// 完了したエピソード（本筋もサブも）
	UPROPERTY(SaveGame)
	FGameplayTagContainer CompletedEpisodes;

	// 世界の時刻（秒。0〜86400）。負ならまだない（設定の DefaultWorldTime から始める）
	UPROPERTY(SaveGame)
	double WorldTimeSeconds = -1.0;

	UPROPERTY(SaveGame)
	FBendsEnvironmentState Environment;

	bool HasCheckpoint() const
	{
		return CheckpointEpisode.IsValid() && CheckpointSection.IsValid();
	}
};

