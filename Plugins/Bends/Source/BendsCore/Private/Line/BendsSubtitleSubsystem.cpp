// Copyright 2022 wevet works All Rights Reserved.

#include "Line/BendsSubtitleSubsystem.h"
#include "Line/BendsVoiceSubsystem.h"
#include "Line/BendsLineSubsystem.h"

#include "BendsCore.h"
#include "BendsCoreSettings.h"
#include "Episode/BendsOperationClock.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(BendsSubtitleSubsystem)

namespace BendsSubtitle
{
	// 小さいほど優先
	int32 GetPriority(EBendsVoiceChannel Channel)
	{
		switch (Channel)
		{
		case EBendsVoiceChannel::Main:  
			return 0;
		case EBendsVoiceChannel::Bark:
			return 1;
		case EBendsVoiceChannel::Ambient:
			return 2;
		default:
			return 3;
		}
	}
}

UBendsSubtitleSubsystem* UBendsSubtitleSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	return World ? World->GetSubsystem<UBendsSubtitleSubsystem>() : nullptr;
}

bool UBendsSubtitleSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId UBendsSubtitleSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UBendsSubtitleSubsystem, STATGROUP_Tickables);
}

void UBendsSubtitleSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	bClockShowSeconds = GetDefault<UBendsCoreSettings>()->bClockShowSeconds;

	// 台詞の再生の仕組みを先に作ってから、通知を受け取る
	UBendsVoiceSubsystem* Voice = Collection.InitializeDependency<UBendsVoiceSubsystem>();
	if (Voice)
	{
		LineStartedHandle = Voice->OnLineStarted().AddUObject(this, &UBendsSubtitleSubsystem::HandleLineStarted);
		LineFinishedHandle = Voice->OnLineFinished().AddUObject(this, &UBendsSubtitleSubsystem::HandleLineFinished);
	}
}

void UBendsSubtitleSubsystem::Deinitialize()
{
	if (UBendsVoiceSubsystem* Voice = UBendsVoiceSubsystem::Get(this))
	{
		Voice->OnLineStarted().Remove(LineStartedHandle);
		Voice->OnLineFinished().Remove(LineFinishedHandle);
	}

	SetClockSource(nullptr);
	ClockTextChanged.Clear();
	ClockVisibilityChanged.Clear();

	Entries.Reset();
	SubtitleShown.Clear();
	SubtitleHidden.Clear();
	AudibilityOverride = nullptr;
	Super::Deinitialize();
}

void UBendsSubtitleSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// 距離と視線は、話者が動くので一定の間隔で判定し直す
	EvaluateTimer += DeltaTime;
	if (EvaluateTimer >= GetDefault<UBendsCoreSettings>()->SubtitleEvaluateInterval)
	{
		EvaluateTimer = 0.f;
		Evaluate();
	}
}

void UBendsSubtitleSubsystem::SetSubtitlesEnabled(bool bEnabled)
{
	if (bSubtitlesEnabled != bEnabled)
	{
		bSubtitlesEnabled = bEnabled;
		Evaluate();
	}
}

void UBendsSubtitleSubsystem::HandleLineStarted(const FBendsVoiceLineEvent& Event)
{
	if (!Event.Line || Event.Line->Subtitle.IsEmpty())
	{
		return;
	}

	FBendsSubtitleEntry& Entry = Entries.AddDefaulted_GetRef();
	Entry.Key = NextKey++;
	Entry.ConversationId = Event.ConversationId;
	Entry.LineId = Event.Line->LineId;
	Entry.Speaker = Event.Line->Speaker;

	Entry.Speaker = Event.Line->Speaker;
	if (const UBendsLineSubsystem* LineSubsystem = UBendsLineSubsystem::Get(this))
	{
		Entry.SpeakerDisplay = LineSubsystem->ResolveSpeakerDisplay(*Event.Line);
	}

	Entry.Channel = Event.Line->Channel;

	Entry.Text = (Entry.Channel == EBendsVoiceChannel::Title || Entry.Channel == EBendsVoiceChannel::Caption)
		? FormatOverlayText(Event.Line->Subtitle)
		: Event.Line->Subtitle;

	Entry.Emitter = Event.Emitter;
	Entry.b2D = Event.b2D;
	Entry.Duration = Event.Duration;
	Entry.StartTime = GetWorld()->GetTimeSeconds();

	Evaluate();
}

void UBendsSubtitleSubsystem::HandleLineFinished(int32 ConversationId, FName LineId, bool bInterrupted)
{
	const int32 Index = Entries.IndexOfByPredicate([&](const FBendsSubtitleEntry& Entry)
		{
			return Entry.ConversationId == ConversationId && Entry.LineId == LineId;
		});

	if (Entries.IsValidIndex(Index))
	{
		SetVisible(Entries[Index], false);
		Entries.RemoveAt(Index);
		Evaluate();   // メインが終わったら、背後の会話の字幕を出せるようになる
	}
}

void UBendsSubtitleSubsystem::Evaluate()
{
	const UBendsCoreSettings* Settings = GetDefault<UBendsCoreSettings>();

	FVector Listener = FVector::ZeroVector;
	const bool bHasListener = GetListenerLocation(Listener);

	// 1. それぞれ、表示の候補になるか
	TArray<int32> Candidates;
	bool bMainCandidate = false;

	for (int32 Index = 0; Index < Entries.Num(); ++Index)
	{
		FBendsSubtitleEntry& Entry = Entries[Index];

		// タイトルと表示は、常に出す（候補の上限にも数えない）
		if (Entry.IsOverlay())
		{
			SetVisible(Entry, true);
			continue;
		}

		bool bCandidate = false;
		if (bSubtitlesEnabled)
		{
			switch (Entry.Channel)
			{
			case EBendsVoiceChannel::Main:
				bCandidate = true;
				bMainCandidate = true;
				break;
			case EBendsVoiceChannel::Ambient:
				bCandidate = bHasListener && IsAudible(Entry, Listener, Settings->AmbientSubtitleDistance);
				break;
			case EBendsVoiceChannel::Bark:
				bCandidate = bHasListener && IsAudible(Entry, Listener, Settings->BarkSubtitleDistance);
				break;
			default:
				break;
			}
		}

		if (bCandidate)
		{
			Candidates.Add(Index);
		}
		else
		{
			SetVisible(Entry, false);
		}
	}

	// 2. メインが出ている間は、背後の会話を出さない
	if (bMainCandidate && Settings->bAmbientOnlyBetweenMain)
	{
		Candidates.RemoveAll([this](int32 Index)
			{
				if (Entries[Index].Channel == EBendsVoiceChannel::Ambient)
				{
					SetVisible(Entries[Index], false);
					return true;
				}
				return false;
			});
	}

	// 3. 優先の順に並べて、上限まで出す（同じ順位なら新しいものを優先）
	Candidates.Sort([this](int32 A, int32 B)
		{
			const int32 PriorityA = BendsSubtitle::GetPriority(Entries[A].Channel);
			const int32 PriorityB = BendsSubtitle::GetPriority(Entries[B].Channel);
			return PriorityA != PriorityB ? PriorityA < PriorityB : Entries[A].StartTime > Entries[B].StartTime;
		});

	for (int32 Order = 0; Order < Candidates.Num(); ++Order)
	{
		SetVisible(Entries[Candidates[Order]], Order < Settings->MaxVisibleSubtitles);
	}
}

bool UBendsSubtitleSubsystem::IsAudible(const FBendsSubtitleEntry& Entry, const FVector& ListenerLocation, float MaxDistance) const
{
	if (AudibilityOverride)
	{
		return AudibilityOverride(Entry, ListenerLocation);
	}

	// 2D の台詞（話者がいない）は、近くで鳴っている扱い
	const USceneComponent* Emitter = Entry.Emitter.Get();
	if (Entry.b2D || !Emitter)
	{
		return true;
	}

	const FVector SpeakerLocation = Emitter->GetComponentLocation();
	if (FVector::DistSquared(SpeakerLocation, ListenerLocation) > FMath::Square(MaxDistance))
	{
		return false;
	}

	if (GetDefault<UBendsCoreSettings>()->bRequireLineOfSight)
	{
		FCollisionQueryParams Params(SCENE_QUERY_STAT(BendsSubtitleLOS), false);
		Params.AddIgnoredActor(UGameplayStatics::GetPlayerPawn(this, 0));
		Params.AddIgnoredActor(Emitter->GetOwner());

		FHitResult Hit;
		if (GetWorld()->LineTraceSingleByChannel(Hit, ListenerLocation, SpeakerLocation, ECC_Visibility, Params))
		{
			return false;   // 壁などにさえぎられている
		}
	}
	return true;
}

bool UBendsSubtitleSubsystem::GetListenerLocation(FVector& OutLocation) const
{
	const APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (PC && PC->PlayerCameraManager)
	{
		OutLocation = PC->PlayerCameraManager->GetCameraLocation();
		return true;
	}
	return false;
}

void UBendsSubtitleSubsystem::SetVisible(FBendsSubtitleEntry& Entry, bool bVisible)
{
	if (Entry.bVisible == bVisible)
	{
		return;
	}

	Entry.bVisible = bVisible;
	if (bVisible)
	{
		SubtitleShown.Broadcast(Entry);
	}
	else
	{
		SubtitleHidden.Broadcast(Entry.Key);
	}
}

void UBendsSubtitleSubsystem::GetVisibleSubtitles(TArray<const FBendsSubtitleEntry*>& OutEntries) const
{
	for (const FBendsSubtitleEntry& Entry : Entries)
	{
		if (Entry.bVisible)
		{
			OutEntries.Add(&Entry);
		}
	}
}

void UBendsSubtitleSubsystem::SetClockSource(UBendsOperationClock* Clock)
{
	if (UBendsOperationClock* Old = ClockSource.Get())
	{
		Old->OnSecondChanged().Remove(ClockSecondHandle);
	}
	ClockSecondHandle.Reset();
	ClockSource = Clock;

	if (Clock)
	{
		ClockSecondHandle = Clock->OnSecondChanged().AddUObject(this, &UBendsSubtitleSubsystem::HandleClockSecond);
		ClockTextChanged.Broadcast(GetClockText());
	}
}

void UBendsSubtitleSubsystem::SetClockVisible(bool bVisible)
{
	if (bClockVisible != bVisible)
	{
		bClockVisible = bVisible;
		ClockVisibilityChanged.Broadcast(bVisible);
		if (bVisible)
		{
			ClockTextChanged.Broadcast(GetClockText());
		}
	}
}

void UBendsSubtitleSubsystem::SetClockShowSeconds(bool bShow)
{
	if (bClockShowSeconds != bShow)
	{
		bClockShowSeconds = bShow;
		ClockTextChanged.Broadcast(GetClockText());
	}
}

FText UBendsSubtitleSubsystem::GetClockText() const
{
	const UBendsOperationClock* Clock = ClockSource.Get();
	return Clock ? Clock->GetDisplayText(bClockShowSeconds) : FText::GetEmpty();
}

void UBendsSubtitleSubsystem::HandleClockSecond(int32 TotalSeconds)
{
	// 秒を出さないときは、分が変わったときだけ通知する
	if (!bClockShowSeconds && TotalSeconds % 60 != 0)
	{
		return;
	}
	ClockTextChanged.Broadcast(GetClockText());
}

FText UBendsSubtitleSubsystem::FormatOverlayText(const FText& Source) const
{
	// {Time} を今の時計の時刻にする（時刻のカードは分までにする）
	const UBendsOperationClock* Clock = ClockSource.Get();
	if (!Clock || !Source.ToString().Contains(TEXT("{Time}")))
	{
		return Source;
	}

	FFormatNamedArguments Args;
	Args.Add(TEXT("Time"), Clock->GetDisplayText(false));
	return FText::Format(FTextFormat(Source), Args);
}

