// Copyright 2022 wevet works All Rights Reserved.

#include "Episode/BendsEpisodeRule.h"
#include "Game/BendsGameModeBase.h"
#include "Episode/Driver/BendsPhaseDriver.h"
#include "Episode/Driver/BendsPhaseDriver_Objectives.h"
#include "Episode/Driver/BendsPhaseDriver_Timeline.h"
#include "Episode/BendsOperationClock.h"
#include "Progress/BendsProgressSubsystem.h"
#include "BendsCore.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(BendsEpisodeRule)

void UBendsEpisodeRule::Initialize(ABendsGameModeBase* InGameMode)
{
	GameMode = InGameMode;
	BuildSections();
}

void UBendsEpisodeRule::BeginEpisode()
{
	if (bRunning)
	{
		return;
	}
	bRunning = true;

	// チェックポイントからの再開なら、そのセクションと行から始める
	FBendsSectionId StartSection;
	FName StartBeat = NAME_None;
	if (UBendsProgressSubsystem* Progress = GetProgress())
	{
		Progress->ConsumeResume(EpisodeId, StartSection, StartBeat);
	}

	if (!StartSection.IsValid() || FindSectionIndex(StartSection) == INDEX_NONE)
	{
		StartSection = Sections.Num() > 0 ? Sections[0].Section : FBendsSectionId();
		StartBeat = NAME_None;
	}
	ResumeBeat = StartBeat;

	UE_LOG(LogBends, Log, TEXT("BeginEpisode %s from %s %s"), *EpisodeId.ToString(), *StartSection.ToString(), *StartBeat.ToString());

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
	PendingSection = FBendsSectionId();
	ResumeBeat = NAME_None;
	SectionChangedEvent.Clear();
	EpisodeEndedEvent.Clear();
	TriggerEvent.Clear();
}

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

void UBendsEpisodeRule::CompleteEpisode()
{
	if (!bRunning)
	{
		return;
	}
	EndCurrentDriver();
	if (CurrentSection.IsValid())
	{
		OnSectionExited(CurrentSection);
	}
	bRunning = false;

	// 完了を記録して保存する（チェックポイントを消す）
	if (UBendsProgressSubsystem* Progress = GetProgress())
	{
		Progress->MarkEpisodeCompleted(EpisodeId);
	}

	OnEpisodeEnd(true);
	EpisodeEndedEvent.Broadcast(true);
}

FName UBendsEpisodeRule::ConsumeResumeBeat()
{
	const FName Beat = ResumeBeat;
	ResumeBeat = NAME_None;
	return Beat;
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

bool UBendsEpisodeRule::NotifyObjective(const FGameplayTag& Objective)
{
	if (UBendsPhaseDriver_Objectives* Objectives = Cast<UBendsPhaseDriver_Objectives>(CurrentDriver))
	{
		return Objectives->NotifyObjective(Objective);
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

void UBendsEpisodeRule::SaveCheckpoint(FName Beat)
{
	if (UBendsProgressSubsystem* Progress = GetProgress())
	{
		Progress->WriteCheckpoint(EpisodeId, CurrentSection, Beat);
	}
}

void UBendsEpisodeRule::RestartFromCheckpoint()
{
	UBendsProgressSubsystem* Progress = GetProgress();
	if (!Progress || !Progress->RequestResume(EpisodeId))
	{
		UE_LOG(LogBends, Warning, TEXT("No checkpoint for %s"), *EpisodeId.ToString());
		return;
	}
	const FString LevelName = UGameplayStatics::GetCurrentLevelName(this, true);
	UGameplayStatics::OpenLevel(this, FName(*LevelName));
}

void UBendsEpisodeRule::OnPlayerDied(AController* Controller)
{
	RestartFromCheckpoint();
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
	if (!bRunning || !Trigger.IsValid())
	{
		return;
	}

	UE_LOG(LogBends, Log, TEXT("Trigger %s (section %s)"), *Trigger.ToString(), *CurrentSection.ToString());

	OnTrigger(Trigger, Context);
	TriggerEvent.Broadcast(Trigger, Context);
}

