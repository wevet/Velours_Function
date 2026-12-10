// Copyright 2022 wevet works All Rights Reserved.

#include "Episode/BendsEpisodeRule.h"
#include "Episode/BendsEpisodeDefinition.h"
#include "Episode/Driver/BendsPhaseDriver.h"
#include "Episode/Driver/BendsPhaseDriver_Objectives.h"
#include "Episode/Driver/BendsPhaseDriver_Timeline.h"
#include "Episode/BendsOperationClock.h"
#include "Progress/BendsProgressSubsystem.h"
#include "Beat/BendsPhaseDriver_Beats.h"
#include "BendsCore.h"


#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(BendsEpisodeRule)


#pragma region Lifecycle
void UBendsEpisodeRule::SetDefinition(const UBendsEpisodeDefinition* InDefinition)
{
	Definition = InDefinition;
	if (Definition && Definition->Episode.IsValid())
	{
		EpisodeId = Definition->Episode;
	}
}

void UBendsEpisodeRule::Initialize()
{
	BuildSections();
}

void UBendsEpisodeRule::BeginEpisode()
{
	if (bRunning)
	{
		return;
	}
	bRunning = true;
	bPaused = false;

	FBendsSectionId StartSection;
	FName StartBeat = NAME_None;
	bool bStartBeatEntered = false;
	bool bResumed = false;

	UBendsProgressSubsystem* Progress = GetProgress();
	if (Progress)
	{
		if (bSubEpisode)
		{
			// サブ：記録があれば続きから
			if (const FBendsEpisodeRecord* Record = Progress->FindSubRecord(EpisodeId))
			{
				StartSection = Record->Section;
				StartBeat = Record->Beat;
				bResumed = true;
			}
			Progress->BeginSubEpisode(EpisodeId);
		}
		else
		{
			// 本筋：チェックポイントからの再開
			bResumed = Progress->ConsumeResume(EpisodeId, StartSection, StartBeat, bStartBeatEntered);
		}
	}

	if (!StartSection.IsValid() || FindSectionIndex(StartSection) == INDEX_NONE)
	{
		StartSection = Sections.Num() > 0 ? Sections[0].Section : FBendsSectionId();
		StartBeat = NAME_None;
		bStartBeatEntered = false;
		bResumed = false;
	}
	ResumeBeat = StartBeat;
	bResumeBeatEntered = bStartBeatEntered;

	// 本筋を最初から始めるときは、始まりをチェックポイントにする（死んだときに戻れるように）
	if (!bSubEpisode && !bResumed && Progress && StartSection.IsValid())
	{
		Progress->WriteCheckpoint(EpisodeId, StartSection);
	}

	UE_LOG(LogBends, Log, TEXT("BeginEpisode %s%s from %s %s"), *EpisodeId.ToString(), bSubEpisode ? TEXT(" (sub)") : TEXT(""),
		*StartSection.ToString(), *StartBeat.ToString());

	OnEpisodeBegin();

	if (StartSection.IsValid())
	{
		SetSection(StartSection);
	}
}

void UBendsEpisodeRule::Shutdown()
{
	EndCurrentDriver();
	if (Clock)
	{
		Clock->Stop();
	}
	bRunning = false;
	bPaused = false;
	PendingSection = FBendsSectionId();
	ResumeBeat = NAME_None;
	bResumeBeatEntered = false;
	SectionChangedEvent.Clear();
	EpisodeEndedEvent.Clear();
	EpisodeSuspendedEvent.Clear();
	TriggerEvent.Clear();
}

void UBendsEpisodeRule::PauseEpisode()
{
	if (!bRunning || bPaused)
	{
		return;
	}

	// 本筋：今の行をチェックポイントにする（行に入ったあとなので、戻るときに FlagsEnter を書かない）
	if (!bSubEpisode)
	{
		const FName Beat = CurrentDriver ? CurrentDriver->GetCurrentBeat() : NAME_None;
		SaveCheckpoint(Beat, true);
	}

	bPaused = true;
	if (Clock)
	{
		bClockWasPaused = Clock->IsPaused();
		Clock->SetPaused(true);
	}

	if (CurrentDriver)
	{
		CurrentDriver->Pause();
	}

	UE_LOG(LogBends, Log, TEXT("Pause %s at %s"), *EpisodeId.ToString(), *CurrentSection.ToString());
	OnEpisodePaused();
}

void UBendsEpisodeRule::ResumeEpisode()
{
	if (!bRunning || !bPaused)
	{
		return;
	}
	bPaused = false;

	if (Clock)
	{
		Clock->SetPaused(bClockWasPaused);
	}

	UE_LOG(LogBends, Log, TEXT("Resume %s at %s"), *EpisodeId.ToString(), *CurrentSection.ToString());

	// ルールの準備（台詞の表の読み直しなど）をしてから、ドライバーを再開する
	OnEpisodeResumed();
	if (CurrentDriver)
	{
		CurrentDriver->Resume();
	}
}

void UBendsEpisodeRule::SuspendEpisode(const FBendsSectionId& Section, FName Beat)
{
	if (!bRunning || !bSubEpisode)
	{
		UE_LOG(LogBends, Warning, TEXT("SuspendEpisode: %s is not a running sub episode."), *EpisodeId.ToString());
		return;
	}

	if (UBendsProgressSubsystem* Progress = GetProgress())
	{
		Progress->SuspendSubEpisode(EpisodeId, Section.IsValid() ? Section : CurrentSection, Beat);
	}

	StopRunning();
	EpisodeSuspendedEvent.Broadcast();
}

void UBendsEpisodeRule::CompleteEpisode()
{
	if (!bRunning)
	{
		return;
	}

	// 完了を記録して保存する
	if (UBendsProgressSubsystem* Progress = GetProgress())
	{
		if (bSubEpisode)
		{
			Progress->MarkSubEpisodeCompleted(EpisodeId);
		}
		else
		{
			Progress->MarkEpisodeCompleted(EpisodeId);
		}
	}

	StopRunning();
	OnEpisodeEnd(true);
	EpisodeEndedEvent.Broadcast(true);
}

void UBendsEpisodeRule::StopRunning()
{
	EndCurrentDriver();
	if (CurrentSection.IsValid())
	{
		OnSectionExited(CurrentSection);
	}
	bRunning = false;
}
#pragma endregion


#pragma region Section
void UBendsEpisodeRule::AddSectionDriver(const FBendsSectionId& Section, UBendsPhaseDriver* Driver, bool bCheckpoint)
{
	if (!Section.IsValid() || FindSectionIndex(Section) != INDEX_NONE)
	{
		UE_LOG(LogBends, Warning, TEXT("AddSection: invalid or duplicated section %s"), *Section.ToString());
		return;
	}

	FBendsSectionEntry& Entry = Sections.AddDefaulted_GetRef();
	Entry.Section = Section;
	Entry.Driver = Driver;
	Entry.bCheckpoint = bCheckpoint;
}

UBendsOperationClock* UBendsEpisodeRule::CreateClock(const TArray<FBendsClockEvent>& Events, const TArray<FBendsClockSpeed>& Speeds)
{
	Clock = NewObject<UBendsOperationClock>(this);
	Clock->Setup(Events, Speeds);
	return Clock;
}

void UBendsEpisodeRule::SetSection(const FBendsSectionId& NewSection)
{
	if (!bRunning || !NewSection.IsValid() || NewSection == CurrentSection)
	{
		return;
	}

	// フックやドライバーの中から呼ばれたら、今の遷移が終わってから処理する
	if (bInTransition)
	{
		PendingSection = NewSection;
		return;
	}

	const int32 Index = FindSectionIndex(NewSection);
	if (Index == INDEX_NONE)
	{
		UE_LOG(LogBends, Warning, TEXT("SetSection: %s is not registered"), *NewSection.ToString());
		return;
	}

	bInTransition = true;

	const FBendsSectionId OldSection = CurrentSection;
	EndCurrentDriver();
	if (OldSection.IsValid())
	{
		OnSectionExited(OldSection);
	}

	const FBendsSectionEntry& Entry = Sections[Index];
	CurrentSection = Entry.Section;
	CurrentDriver = Entry.Driver;
	TimeInSection = 0.f;

	// 行のチェックポイントから再開するときは、セクションのチェックポイントで上書きしない
	if (Entry.bCheckpoint && ResumeBeat.IsNone())
	{
		SaveCheckpoint();
	}

	UE_LOG(LogBends, Log, TEXT("Section %s -> %s"), *OldSection.ToString(), *CurrentSection.ToString());

	OnSectionEntered(CurrentSection);
	SectionChangedEvent.Broadcast(OldSection, CurrentSection);

	// フックとイベントの後に始める（ドライバーがすぐ完了しても順番が崩れない）
	if (CurrentDriver)
	{
		CurrentDriver->Begin();
	}

	bInTransition = false;

	if (PendingSection.IsValid())
	{
		const FBendsSectionId Next = PendingSection;
		PendingSection = FBendsSectionId();
		SetSection(Next);
	}
}

bool UBendsEpisodeRule::AdvanceSection()
{
	const int32 Index = FindSectionIndex(CurrentSection);
	if (Index == INDEX_NONE || !Sections.IsValidIndex(Index + 1))
	{
		return false;
	}
	SetSection(Sections[Index + 1].Section);
	return true;
}

FName UBendsEpisodeRule::ConsumeResumeBeat(bool& bOutBeatEntered)
{
	const FName Beat = ResumeBeat;
	bOutBeatEntered = bResumeBeatEntered;
	ResumeBeat = NAME_None;
	bResumeBeatEntered = false;
	return Beat;
}

void UBendsEpisodeRule::SetNextEntryBeat(FName Beat)
{
	ResumeBeat = Beat;
	bResumeBeatEntered = false;
}

void UBendsEpisodeRule::HandleDriverFinished(UBendsPhaseDriver* Driver, const FBendsSectionId& NextSection)
{
	if (!bRunning || Driver != CurrentDriver)
	{
		return;
	}

	if (NextSection.IsValid())
	{
		SetSection(NextSection);
	}
	else if (!AdvanceSection())
	{
		CompleteEpisode(); // 最後のセクションが終わった
	}
}

void UBendsEpisodeRule::HandleDriverFailed(UBendsPhaseDriver* Driver)
{
	if (!bRunning || Driver != CurrentDriver)
	{
		return;
	}
	OnSectionFailed(CurrentSection);
}

void UBendsEpisodeRule::OnSectionFailed(const FBendsSectionId& Section)
{
	RestartFromCheckpoint();
}
#pragma endregion


#pragma region Checkpoint
void UBendsEpisodeRule::SaveCheckpoint(FName Beat, bool bBeatEntered)
{
	UBendsProgressSubsystem* Progress = GetProgress();
	if (!Progress)
	{
		return;
	}

	if (bSubEpisode)
	{
		Progress->WriteSubCheckpoint(EpisodeId, CurrentSection, Beat);
	}
	else
	{
		Progress->WriteCheckpoint(EpisodeId, CurrentSection, Beat, bBeatEntered);
	}
}

void UBendsEpisodeRule::RestartFromCheckpoint()
{
	UBendsProgressSubsystem* Progress = GetProgress();
	if (!Progress)
	{
		return;
	}

	// 再開は常に本筋のチェックポイントから。遊んでいたサブがあれば、サブシステムがそのサブの記録から続ける
	const FGameplayTag MainEpisode = Progress->GetCheckpointEpisode();
	if (!Progress->RequestResume(MainEpisode))
	{
		UE_LOG(LogBends, Warning, TEXT("No checkpoint for %s"), *MainEpisode.ToString());
		return;
	}

	const FString LevelName = UGameplayStatics::GetCurrentLevelName(this, true);
	UGameplayStatics::OpenLevel(this, FName(*LevelName));
}

void UBendsEpisodeRule::OnPlayerDied(AController* Controller)
{
	RestartFromCheckpoint();
}
#pragma endregion


#pragma region Misc
bool UBendsEpisodeRule::NotifyObjective(const FGameplayTag& Objective)
{
	if (bPaused)
	{
		return false;
	}

	if (UBendsPhaseDriver_Objectives* Objectives = Cast<UBendsPhaseDriver_Objectives>(CurrentDriver))
	{
		return Objectives->NotifyObjective(Objective);
	}
	if (UBendsPhaseDriver_Beats* Beats = Cast<UBendsPhaseDriver_Beats>(CurrentDriver))
	{
		return Beats->NotifyObjective(Objective);
	}
	return false;
}

void UBendsEpisodeRule::ResolveHold(const FGameplayTag& EventTag)
{
	if (UBendsPhaseDriver_Timeline* Timeline = Cast<UBendsPhaseDriver_Timeline>(CurrentDriver))
	{
		Timeline->ResolveHold(EventTag);
	}
	else if (Clock)
	{
		Clock->ReleaseHold(EventTag);
	}
}

void UBendsEpisodeRule::AddFlag(const FGameplayTag& Flag, int32 Delta)
{
	if (UBendsProgressSubsystem* Progress = GetProgress())
	{
		Progress->AddFlag(Flag, Delta);
	}
}

int32 UBendsEpisodeRule::GetFlag(const FGameplayTag& Flag) const
{
	const UBendsProgressSubsystem* Progress = GetProgress();
	return Progress ? Progress->GetFlag(Flag) : 0;
}

UWorld* UBendsEpisodeRule::GetWorld() const
{
	if (HasAnyFlags(RF_ClassDefaultObject))
	{
		return nullptr;
	}
	const UObject* Outer = GetOuter();
	return Outer ? Outer->GetWorld() : nullptr;
}

void UBendsEpisodeRule::Tick(float DeltaTime)
{
	TimeInSection += DeltaTime;

	if (CurrentDriver)
	{
		CurrentDriver->Tick(DeltaTime);
	}
	if (bSectionTickEnabled && CurrentSection.IsValid())
	{
		OnSectionTick(CurrentSection, DeltaTime);
	}
}

TStatId UBendsEpisodeRule::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UBendsEpisodeRule, STATGROUP_Tickables);
}

ETickableTickType UBendsEpisodeRule::GetTickableTickType() const
{
	return HasAnyFlags(RF_ClassDefaultObject) ? ETickableTickType::Never : ETickableTickType::Conditional;
}

UBendsProgressSubsystem* UBendsEpisodeRule::GetProgress() const
{
	return UBendsProgressSubsystem::Get(this);
}

int32 UBendsEpisodeRule::FindSectionIndex(const FBendsSectionId& Section) const
{
	return Sections.IndexOfByPredicate([&Section](const FBendsSectionEntry& Entry)
		{
			return Entry.Section == Section;
		});
}

void UBendsEpisodeRule::EndCurrentDriver()
{
	if (UBendsPhaseDriver* Driver = CurrentDriver)
	{
		CurrentDriver = nullptr;
		Driver->End();
	}
}

void UBendsEpisodeRule::SendTrigger(const FGameplayTag& Trigger, const FBendsTriggerContext& Context)
{
	// 止まっているルールには届けない（サブの間のトリガーは、サブにだけ届く）
	if (!bRunning || bPaused || !Trigger.IsValid())
	{
		return;
	}

	UE_LOG(LogBends, Log, TEXT("Trigger %s (section %s)"), *Trigger.ToString(), *CurrentSection.ToString());

	OnTrigger(Trigger, Context);
	TriggerEvent.Broadcast(Trigger, Context);
}
#pragma endregion

