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

void UBendsProgressSubsystem::WriteCheckpoint(const FGameplayTag& Episode, const FBendsSectionId& Section, FName Beat)
{
	CheckpointEpisode = Episode;
	CheckpointSection = Section;
	CheckpointBeat = Beat;
	CheckpointFlags = Flags; // チェックポイント以降に立ったフラグは、再開時に戻す

	UE_LOG(LogBends, Log, TEXT("Checkpoint %s %s %s"), *Episode.ToString(), *Section.ToString(), *Beat.ToString());
	RequestSave();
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
	CheckpointFlags = Flags;
	bResumePending = false;
	RequestSave();
}

void UBendsProgressSubsystem::ResetProgress()
{
	Flags.Reset();
	CheckpointFlags.Reset();
	ClearCheckpoint();
	CompletedEpisodes.Reset();
	bResumePending = false;
}

FBendsProgressSnapshot UBendsProgressSubsystem::MakeSnapshot() const
{
	FBendsProgressSnapshot Snapshot;
	Snapshot.Version = FBendsProgressSnapshot::CurrentVersion;
	Snapshot.Flags = CheckpointFlags;
	Snapshot.CheckpointEpisode = CheckpointEpisode;
	Snapshot.CheckpointSection = CheckpointSection;
	Snapshot.CheckpointBeat = CheckpointBeat;
	Snapshot.CompletedEpisodes = CompletedEpisodes;
	return Snapshot;
}

void UBendsProgressSubsystem::ApplySnapshot(const FBendsProgressSnapshot& Snapshot)
{
	CheckpointFlags = Snapshot.Flags;
	Flags = Snapshot.Flags;
	CompletedEpisodes = Snapshot.CompletedEpisodes;
	bResumePending = false;   // 再開するかは、続きから始めるときに RequestResume で決める

	// バージョン 1 はフェーズをタグで持っていたので、チェックポイントは読めない（フラグと完了は残す）
	if (Snapshot.Version < FBendsProgressSnapshot::CurrentVersion)
	{
		UE_LOG(LogBends, Warning, TEXT("Progress version %d is old. The checkpoint is discarded."), Snapshot.Version);
		ClearCheckpoint();
		return;
	}

	CheckpointEpisode = Snapshot.CheckpointEpisode;
	CheckpointSection = Snapshot.CheckpointSection;
	CheckpointBeat = Snapshot.CheckpointBeat;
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
}

bool UBendsProgressSubsystem::RequestResume(const FGameplayTag& Episode)
{
	if (!HasCheckpoint(Episode))
	{
		return false;
	}
	Flags = CheckpointFlags;
	bResumePending = true;
	return true;
}

bool UBendsProgressSubsystem::ConsumeResume(const FGameplayTag& Episode, FBendsSectionId& OutSection, FName& OutBeat)
{
	if (!bResumePending || CheckpointEpisode != Episode)
	{
		return false;
	}
	bResumePending = false;
	OutSection = CheckpointSection;
	OutBeat = CheckpointBeat;
	return true;
}

bool UBendsProgressSubsystem::HasCheckpoint(const FGameplayTag& Episode) const
{
	return CheckpointEpisode.IsValid() && CheckpointEpisode == Episode && CheckpointSection.IsValid();
}

