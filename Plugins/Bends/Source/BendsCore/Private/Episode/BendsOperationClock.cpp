// Copyright 2022 wevet works All Rights Reserved.


#include "Episode/BendsOperationClock.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(BendsOperationClock)


bool FBendsClockTime::Parse(const FString& Source, FBendsClockTime& OutTime)
{
	TArray<FString> Parts;
	Source.TrimStartAndEnd().ParseIntoArray(Parts, TEXT(":"), true);
	if (Parts.Num() < 2 || Parts.Num() > 3)
	{
		return false;
	}

	OutTime.Hour = FCString::Atoi(*Parts[0]);
	OutTime.Minute = FCString::Atoi(*Parts[1]);
	OutTime.Second = Parts.Num() == 3 ? FCString::Atoi(*Parts[2]) : 0;
	return OutTime.Hour >= 0 && OutTime.Hour < 48 && OutTime.Minute >= 0 && OutTime.Minute < 60 && OutTime.Second >= 0 && OutTime.Second < 60;
}

FBendsClockTime FBendsClockTime::FromSeconds(double Seconds)
{
	const int32 Total = FMath::FloorToInt(Seconds);
	return FBendsClockTime(Total / 3600, (Total / 60) % 60, Total % 60);
}


void UBendsOperationClock::Setup(const TArray<FBendsClockEvent>& InEvents, const TArray<FBendsClockSpeed>& InSpeeds)
{
	Events = InEvents;
	Events.StableSort([](const FBendsClockEvent& A, const FBendsClockEvent& B)
		{
			return A.Time.ToSeconds() < B.Time.ToSeconds();
		});

	Speeds = InSpeeds;
	Speeds.StableSort([](const FBendsClockSpeed& A, const FBendsClockSpeed& B)
		{
			return A.From.ToSeconds() < B.From.ToSeconds();
		});
}

void UBendsOperationClock::StartAt(const FBendsClockTime& Time, bool bStartPaused)
{
	CurrentSeconds = Time.ToSeconds();
	HoldingTag = FGameplayTag();
	bRunning = true;
	bPaused = bStartPaused;

	ResetNextEventIndex();

	LastWholeSecond = GetTotalSeconds();
	SecondChanged.Broadcast(LastWholeSecond);
	FireDueEvents();
}

void UBendsOperationClock::Stop()
{
	bRunning = false;
	HoldingTag = FGameplayTag();
}

void UBendsOperationClock::ReleaseHold(const FGameplayTag& EventTag)
{
	if (HoldingTag.IsValid() && HoldingTag == EventTag)
	{
		HoldingTag = FGameplayTag();
		FireDueEvents(); // 同じ時刻に続くイベントがあれば発火
	}
}


UWorld* UBendsOperationClock::GetWorld() const
{
	if (HasAnyFlags(RF_ClassDefaultObject))
	{
		return nullptr;
	}
	const UObject* Outer = GetOuter();
	return Outer ? Outer->GetWorld() : nullptr;
}

void UBendsOperationClock::Tick(float DeltaTime)
{
	if (!HoldingTag.IsValid())
	{
		double Next = CurrentSeconds + DeltaTime * GetCurrentScale();

		// 行の目印の時刻を越えない（プレイヤーがゆっくり進めても、物語の時刻を追い越さない）
		if (SoftHoldSeconds >= 0.0 && Next > SoftHoldSeconds)
		{
			Next = FMath::Max(CurrentSeconds, SoftHoldSeconds);
		}

		CurrentSeconds = Next;
		FireDueEvents();
	}

	const int32 Whole = GetTotalSeconds();
	if (Whole != LastWholeSecond)
	{
		LastWholeSecond = Whole;
		SecondChanged.Broadcast(Whole);
	}
}

void UBendsOperationClock::FireDueEvents()
{
	while (bRunning && !HoldingTag.IsValid() && Events.IsValidIndex(NextEventIndex))
	{
		const FBendsClockEvent& Event = Events[NextEventIndex];
		const double EventSeconds = Event.Time.ToSeconds();
		if (EventSeconds > CurrentSeconds)
		{
			break;
		}

		++NextEventIndex;

		// 受け側でSetupやStartAtが呼ばれても安全なように、先にコピーする
		const FGameplayTag Tag = Event.EventTag;
		const bool bHold = Event.bHold;

		if (bHold)
		{
			// 時計をイベントの時刻に揃えて止める
			CurrentSeconds = EventSeconds;
			HoldingTag = Tag;
		}

		ClockEvent.Broadcast(Tag, bHold);
	}
}

float UBendsOperationClock::GetCurrentScale() const
{
	if (ScaleOverride >= 0.f)
	{
		return ScaleOverride;
	}

	float Scale = 1.f;
	for (const FBendsClockSpeed& Speed : Speeds)
	{
		if (Speed.From.ToSeconds() > CurrentSeconds)
		{
			break;
		}
		Scale = Speed.TimeScale;
	}
	return Scale;
}

TStatId UBendsOperationClock::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UBendsOperationClock, STATGROUP_Tickables);
}

ETickableTickType UBendsOperationClock::GetTickableTickType() const
{
	return HasAnyFlags(RF_ClassDefaultObject) ? ETickableTickType::Never : ETickableTickType::Conditional;
}


void UBendsOperationClock::ResetNextEventIndex()
{
	NextEventIndex = 0;
	while (Events.IsValidIndex(NextEventIndex) && Events[NextEventIndex].Time.ToSeconds() < CurrentSeconds)
	{
		++NextEventIndex;
	}
}

void UBendsOperationClock::JumpTo(const FBendsClockTime& Time)
{
	if (!bRunning)
	{
		StartAt(Time);
		return;
	}

	// 場面の切り替え：飛ばした間のイベントは鳴らさない。イベントのホールドも解く
	CurrentSeconds = Time.ToSeconds();
	HoldingTag = FGameplayTag();
	ResetNextEventIndex();

	LastWholeSecond = GetTotalSeconds();
	SecondChanged.Broadcast(LastWholeSecond);
	FireDueEvents();   // ちょうどその時刻のイベントは鳴らす
}

FText UBendsOperationClock::GetDisplayText() const
{
	return GetDisplayText(true);
}

FText UBendsOperationClock::GetDisplayText(bool bWithSeconds) const
{
	const int32 Total = GetTotalSeconds();
	return bWithSeconds
		? FText::FromString(FString::Printf(TEXT("%02d:%02d:%02d"), (Total / 3600) % 24, (Total / 60) % 60, Total % 60))
		: FText::FromString(FString::Printf(TEXT("%02d:%02d"), (Total / 3600) % 24, (Total / 60) % 60));
}
