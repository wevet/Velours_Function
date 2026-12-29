// Copyright 2022 wevet works All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Progress/BendsProgressTypes.h"
#include "BendsProgressSubsystem.generated.h"

DECLARE_MULTICAST_DELEGATE_OneParam(FBendsProgressSaveRequested, const FBendsProgressSnapshot& /*Snapshot*/);

/**
 * Progress that carries over across maps (flags, checkpoints, sub episodes).
 * When implementing the save function, write this data to the SaveGame file.
 */
UCLASS()
class BENDSCORE_API UBendsProgressSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static UBendsProgressSubsystem* Get(const UObject* WorldContext);

#pragma region Flag
	void AddFlag(const FGameplayTag& Flag, int32 Delta = 1);
	void SetFlag(const FGameplayTag& Flag, int32 Value);
	int32 GetFlag(const FGameplayTag& Flag) const;
	bool HasFlag(const FGameplayTag& Flag) const { return GetFlag(Flag) != 0; }
	const TMap<FGameplayTag, int32>& GetAllFlags() const { return Flags; }
#pragma endregion

#pragma region Main
	// 本筋のチェックポイント。Beat が None ならセクションの最初から。bBeatEntered は、行に入ったあとで書いたか
	void WriteCheckpoint(const FGameplayTag& Episode, const FBendsSectionId& Section, FName Beat = NAME_None, bool bBeatEntered = false);
	bool RequestResume(const FGameplayTag& Episode);
	bool ConsumeResume(const FGameplayTag& Episode, FBendsSectionId& OutSection, FName& OutBeat, bool& bOutBeatEntered);
	bool HasCheckpoint(const FGameplayTag& Episode) const;
	bool HasAnyCheckpoint() const { return CheckpointEpisode.IsValid() && CheckpointSection.IsValid(); }
	bool IsResumePending() const { return bResumePending; }
	const FGameplayTag& GetCheckpointEpisode() const { return CheckpointEpisode; }

	// 本筋の完了（チェックポイントを消し、保存の通知を出す）
	void MarkEpisodeCompleted(const FGameplayTag& Episode);
#pragma endregion

#pragma region Sub
	// サブを遊び始める（記録がなければ Start から）
	void BeginSubEpisode(const FGameplayTag& Episode);
	// サブのチェックポイント
	void WriteSubCheckpoint(const FGameplayTag& Episode, const FBendsSectionId& Section, FName Beat);
	// パートの区切り。次に遊ぶときに始める場所を書いて Held にする
	void SuspendSubEpisode(const FGameplayTag& Episode, const FBendsSectionId& Section, FName Beat);
	// 完了にせずにやめる。フラグは最後のチェックポイントまで戻す
	void AbortSubEpisode(const FGameplayTag& Episode);
	// 完了
	void MarkSubEpisodeCompleted(const FGameplayTag& Episode);

	const FBendsEpisodeRecord* FindSubRecord(const FGameplayTag& Episode) const { return SubEpisodes.Find(Episode); }
	const TMap<FGameplayTag, FBendsEpisodeRecord>& GetSubRecords() const { return SubEpisodes; }
	const FGameplayTag& GetPlayingSubEpisode() const { return PlayingSubEpisode; }
#pragma endregion

	bool IsEpisodeCompleted(const FGameplayTag& Episode) const { return CompletedEpisodes.HasTagExact(Episode); }

	// 次のワールドで始める本筋の予約（メニューなどが、レベルを開く前に呼ぶ）
	void SetNextEpisode(const FGameplayTag& Episode) { NextEpisode = Episode; }
	FGameplayTag ConsumeNextEpisode();

	const FGameplayTag& GetNextEpisode() const { return NextEpisode; }

	// 新しく始めるとき
	void ResetProgress();

	// 保存と読み込み
	FBendsProgressSnapshot MakeSnapshot() const;
	void ApplySnapshot(const FBendsProgressSnapshot& Snapshot);
	FBendsProgressSaveRequested& OnSaveRequested() { return SaveRequested; }

	// 世界の時刻（秒）。UBendsWorldTimeSubsystem が毎フレーム書く。負ならまだない
	void SetWorldTime(double InSeconds) { WorldTimeSeconds = InSeconds; }
	double GetWorldTime() const { return WorldTimeSeconds; }

	// 今の環境。UBendsEnvironmentSubsystem が変わるたびに書く。保存に入るのはチェックポイントの時点のもの
	void SetEnvironment(const FBendsEnvironmentState& InState) { Environment = InState; }
	const FBendsEnvironmentState& GetEnvironment() const { return Environment; }

private:
	void RequestSave();
	// チェックポイントの時点のフラグと環境を覚える
	void CommitFlags() { CheckpointFlags = Flags; CheckpointEnvironment = Environment; }
	void ClearCheckpoint();

	TMap<FGameplayTag, int32> Flags;
	TMap<FGameplayTag, int32> CheckpointFlags;

	FGameplayTag CheckpointEpisode;
	FBendsSectionId CheckpointSection;
	FName CheckpointBeat;
	bool bCheckpointBeatEntered = false;

	TMap<FGameplayTag, FBendsEpisodeRecord> SubEpisodes;
	FGameplayTag PlayingSubEpisode;

	FGameplayTagContainer CompletedEpisodes;
	FGameplayTag NextEpisode;
	bool bResumePending = false;

	FBendsProgressSaveRequested SaveRequested;
	double WorldTimeSeconds = -1.0;

	FBendsEnvironmentState Environment;
	FBendsEnvironmentState CheckpointEnvironment;
};

