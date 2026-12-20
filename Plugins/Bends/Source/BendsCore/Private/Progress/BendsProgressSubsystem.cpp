// Copyright 2022 wevet works All Rights Reserved.

#include "Progress/BendsProgressSubsystem.h"
#include "BendsCore.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(BendsProgressSubsystem)

UBendsProgressSubsystem* UBendsProgressSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<UBendsProgressSubsystem>() : nullptr;
}

#pragma region Flag
void UBendsProgressSubsystem::AddFlag(const FGameplayTag& Flag, int32 Delta)
{
	if (Flag.IsValid())
	{
		Flags.FindOrAdd(Flag) += Delta;
	}
}

void UBendsProgressSubsystem::SetFlag(const FGameplayTag& Flag, int32 Value)
{
	if (Flag.IsValid())
	{
		Flags.FindOrAdd(Flag) = Value;
	}
}

int32 UBendsProgressSubsystem::GetFlag(const FGameplayTag& Flag) const
{
	const int32* Value = Flags.Find(Flag);
	return Value ? *Value : 0;
}
#pragma endregion

#pragma region Main
void UBendsProgressSubsystem::WriteCheckpoint(const FGameplayTag& Episode, const FBendsSectionId& Section, FName Beat, bool bBeatEntered)
{
	CheckpointEpisode = Episode;
	CheckpointSection = Section;
	CheckpointBeat = Beat;
	bCheckpointBeatEntered = bBeatEntered && !Beat.IsNone();
	CommitFlags(); // チェックポイント以降に立ったフラグは、再開時に戻す

	UE_LOG(LogBends, Log, TEXT("Checkpoint %s %s %s%s"), *Episode.ToString(), *Section.ToString(), *Beat.ToString(),
		bCheckpointBeatEntered ? TEXT(" (entered)") : TEXT(""));
	RequestSave();
}

bool UBendsProgressSubsystem::RequestResume(const FGameplayTag& Episode)
{
	if (!HasCheckpoint(Episode))
	{
		return false;
	}

	Flags = CheckpointFlags;
	Environment = CheckpointEnvironment;
	bResumePending = true;
	return true;
}

bool UBendsProgressSubsystem::ConsumeResume(const FGameplayTag& Episode, FBendsSectionId& OutSection, FName& OutBeat, bool& bOutBeatEntered)
{
	if (!bResumePending || CheckpointEpisode != Episode)
	{
		return false;
	}
	bResumePending = false;
	OutSection = CheckpointSection;
	OutBeat = CheckpointBeat;
	bOutBeatEntered = bCheckpointBeatEntered;
	return true;
}

bool UBendsProgressSubsystem::HasCheckpoint(const FGameplayTag& Episode) const
{
	return CheckpointEpisode.IsValid() && CheckpointEpisode == Episode && CheckpointSection.IsValid();
}

void UBendsProgressSubsystem::MarkEpisodeCompleted(const FGameplayTag& Episode)
{
	if (!Episode.IsValid())
	{
		return;
	}

	CompletedEpisodes.AddTag(Episode);

	// 終わったエピソードのチェックポイントは不要。フラグは次のエピソードへ持ち越す
	if (CheckpointEpisode == Episode)
	{
		ClearCheckpoint();
	}
	CommitFlags();
	bResumePending = false;
	RequestSave();
}
#pragma endregion

#pragma region Sub
void UBendsProgressSubsystem::BeginSubEpisode(const FGameplayTag& Episode)
{
	if (!Episode.IsValid())
	{
		return;
	}

	FBendsEpisodeRecord& Record = SubEpisodes.FindOrAdd(Episode);
	if (!Record.Section.IsValid())
	{
		Record.Section = FBendsSectionId::MakeStart();
		Record.Beat = NAME_None;
	}
	Record.State = EBendsEpisodeState::Playing;
	PlayingSubEpisode = Episode;
}

void UBendsProgressSubsystem::WriteSubCheckpoint(const FGameplayTag& Episode, const FBendsSectionId& Section, FName Beat)
{
	FBendsEpisodeRecord& Record = SubEpisodes.FindOrAdd(Episode);
	Record.State = EBendsEpisodeState::Playing;
	Record.Section = Section;
	Record.Beat = Beat;
	CommitFlags();

	UE_LOG(LogBends, Log, TEXT("Sub checkpoint %s %s %s"), *Episode.ToString(), *Section.ToString(), *Beat.ToString());
	RequestSave();
}

void UBendsProgressSubsystem::SuspendSubEpisode(const FGameplayTag& Episode, const FBendsSectionId& Section, FName Beat)
{
	FBendsEpisodeRecord& Record = SubEpisodes.FindOrAdd(Episode);
	Record.State = EBendsEpisodeState::Held;
	Record.Section = Section;
	Record.Beat = Beat;
	if (PlayingSubEpisode == Episode)
	{
		PlayingSubEpisode = FGameplayTag();
	}
	CommitFlags();

	UE_LOG(LogBends, Log, TEXT("Sub suspended %s at %s %s"), *Episode.ToString(), *Section.ToString(), *Beat.ToString());
	RequestSave();
}

void UBendsProgressSubsystem::AbortSubEpisode(const FGameplayTag& Episode)
{
	// 最後のチェックポイントのあとで立ったフラグは戻す
	Flags = CheckpointFlags;

	if (FBendsEpisodeRecord* Record = SubEpisodes.Find(Episode))
	{
		// 一度も進んでいなければ記録を消す（Available に戻る）。進んでいれば Held
		if (Record->Section == FBendsSectionId::MakeStart() && Record->Beat.IsNone())
		{
			SubEpisodes.Remove(Episode);
		}
		else
		{
			Record->State = EBendsEpisodeState::Held;
		}
	}

	if (PlayingSubEpisode == Episode)
	{
		PlayingSubEpisode = FGameplayTag();
	}
}

void UBendsProgressSubsystem::MarkSubEpisodeCompleted(const FGameplayTag& Episode)
{
	if (!Episode.IsValid())
	{
		return;
	}

	CompletedEpisodes.AddTag(Episode);
	SubEpisodes.Remove(Episode);
	if (PlayingSubEpisode == Episode)
	{
		PlayingSubEpisode = FGameplayTag();
	}
	CommitFlags();
	RequestSave();
}
#pragma endregion

FGameplayTag UBendsProgressSubsystem::ConsumeNextEpisode()
{
	const FGameplayTag Episode = NextEpisode;
	NextEpisode = FGameplayTag();
	return Episode;
}

void UBendsProgressSubsystem::ResetProgress()
{
	Flags.Reset();
	CheckpointFlags.Reset();
	ClearCheckpoint();
	SubEpisodes.Reset();
	PlayingSubEpisode = FGameplayTag();
	CompletedEpisodes.Reset();
	NextEpisode = FGameplayTag();
	bResumePending = false;
	WorldTimeSeconds = -1.0;

	Environment = FBendsEnvironmentState();
	CheckpointEnvironment = FBendsEnvironmentState();
}

FBendsProgressSnapshot UBendsProgressSubsystem::MakeSnapshot() const
{
	FBendsProgressSnapshot Snapshot;
	Snapshot.Version = FBendsProgressSnapshot::CurrentVersion;
	Snapshot.Flags = CheckpointFlags;
	Snapshot.CheckpointEpisode = CheckpointEpisode;
	Snapshot.CheckpointSection = CheckpointSection;
	Snapshot.CheckpointBeat = CheckpointBeat;
	Snapshot.bCheckpointBeatEntered = bCheckpointBeatEntered;
	Snapshot.SubEpisodes = SubEpisodes;
	Snapshot.PlayingSubEpisode = PlayingSubEpisode;
	Snapshot.CompletedEpisodes = CompletedEpisodes;
	Snapshot.WorldTimeSeconds = WorldTimeSeconds;
	Snapshot.Environment = CheckpointEnvironment;
	return Snapshot;
}

void UBendsProgressSubsystem::ApplySnapshot(const FBendsProgressSnapshot& Snapshot)
{
	CheckpointFlags = Snapshot.Flags;
	Flags = Snapshot.Flags;
	CompletedEpisodes = Snapshot.CompletedEpisodes;
	SubEpisodes = Snapshot.SubEpisodes;
	PlayingSubEpisode = Snapshot.PlayingSubEpisode;
	bResumePending = false;   // 再開するかは、続きから始めるときに RequestResume で決める
	// バージョン 3 までは世界の時刻がない
	WorldTimeSeconds = Snapshot.Version >= 4 ? Snapshot.WorldTimeSeconds : -1.0;

	// バージョン 4 までは環境がない（レベルの設定のまま）
	CheckpointEnvironment = Snapshot.Version >= 5 ? Snapshot.Environment : FBendsEnvironmentState();
	Environment = CheckpointEnvironment;

	// バージョン 1 はフェーズをタグで持っていたので、チェックポイントは読めない（フラグと完了は残す）
	if (Snapshot.Version < 2)
	{
		UE_LOG(LogBends, Warning, TEXT("Progress version %d is old. The checkpoint is discarded."), Snapshot.Version);
		ClearCheckpoint();
		return;
	}

	CheckpointEpisode = Snapshot.CheckpointEpisode;
	CheckpointSection = Snapshot.CheckpointSection;
	CheckpointBeat = Snapshot.CheckpointBeat;
	bCheckpointBeatEntered = Snapshot.bCheckpointBeatEntered;
}

void UBendsProgressSubsystem::RequestSave()
{
	SaveRequested.Broadcast(MakeSnapshot());
}

void UBendsProgressSubsystem::ClearCheckpoint()
{
	CheckpointEpisode = FGameplayTag();
	CheckpointSection = FBendsSectionId();
	CheckpointBeat = NAME_None;
	bCheckpointBeatEntered = false;
}

