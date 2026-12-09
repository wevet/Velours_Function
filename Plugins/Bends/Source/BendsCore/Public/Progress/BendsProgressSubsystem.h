// Copyright 2022 wevet works All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Progress/BendsProgressTypes.h"
#include "BendsProgressSubsystem.generated.h"

DECLARE_MULTICAST_DELEGATE_OneParam(FBendsProgressSaveRequested, const FBendsProgressSnapshot& /*Snapshot*/);

/**
 * Progress that carries over across maps (flags, checkpoints).
 * When implementing the save function, write this data to the SaveGame file.
 */
UCLASS()
class BENDSCORE_API UBendsProgressSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static UBendsProgressSubsystem* Get(const UObject* WorldContext);

	// フラグ
	void AddFlag(const FGameplayTag& Flag, int32 Delta = 1);
	void SetFlag(const FGameplayTag& Flag, int32 Value);
	int32 GetFlag(const FGameplayTag& Flag) const;
	bool HasFlag(const FGameplayTag& Flag) const { return GetFlag(Flag) != 0; }

	// チェックポイント。Beat が None なら、セクションの最初の行から再開する
	void WriteCheckpoint(const FGameplayTag& Episode, const FBendsSectionId& Section, FName Beat = NAME_None);
	bool RequestResume(const FGameplayTag& Episode);
	bool ConsumeResume(const FGameplayTag& Episode, FBendsSectionId& OutSection, FName& OutBeat);
	bool HasCheckpoint(const FGameplayTag& Episode) const;
	bool HasAnyCheckpoint() const { return CheckpointEpisode.IsValid() && CheckpointSection.IsValid(); }
	const FGameplayTag& GetCheckpointEpisode() const { return CheckpointEpisode; }

	// エピソードの完了（チェックポイントを消し、保存の通知を出す）
	void MarkEpisodeCompleted(const FGameplayTag& Episode);
	bool IsEpisodeCompleted(const FGameplayTag& Episode) const { return CompletedEpisodes.HasTagExact(Episode); }

	// 新しく始めるとき
	void ResetProgress();

	// 保存と読み込み
	FBendsProgressSnapshot MakeSnapshot() const;
	void ApplySnapshot(const FBendsProgressSnapshot& Snapshot);
	FBendsProgressSaveRequested& OnSaveRequested() { return SaveRequested; }

	// セーブ用
	const TMap<FGameplayTag, int32>& GetAllFlags() const { return Flags; }

private:
	void RequestSave();
	void ClearCheckpoint();

	TMap<FGameplayTag, int32> Flags;
	TMap<FGameplayTag, int32> CheckpointFlags;
	FGameplayTag CheckpointEpisode;
	FBendsSectionId CheckpointSection;
	FName CheckpointBeat;
	FGameplayTagContainer CompletedEpisodes;
	bool bResumePending = false;

	FBendsProgressSaveRequested SaveRequested;
};

