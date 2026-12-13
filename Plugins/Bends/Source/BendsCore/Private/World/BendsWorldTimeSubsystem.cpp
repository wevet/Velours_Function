// Copyright 2022 wevet works All Rights Reserved.

#include "World/BendsWorldTimeSubsystem.h"
#include "Episode/BendsEpisodeSubsystem.h"
#include "Episode/BendsEpisodeRule.h"
#include "Episode/BendsEpisodeDefinition.h"
#include "Episode/BendsOperationClock.h"
#include "Progress/BendsProgressSubsystem.h"
#include "BendsCore.h"
#include "BendsCoreSettings.h"
#include "Engine/World.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(BendsWorldTimeSubsystem)

namespace BendsWorldTime
{
	static constexpr double DaySeconds = 86400.0;
}

UBendsWorldTimeSubsystem* UBendsWorldTimeSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	return World ? World->GetSubsystem<UBendsWorldTimeSubsystem>() : nullptr;
}

bool UBendsWorldTimeSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId UBendsWorldTimeSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UBendsWorldTimeSubsystem, STATGROUP_Tickables);
}

void UBendsWorldTimeSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	// 保存した時刻から。なければ設定の時刻から
	const UBendsProgressSubsystem* Progress = UBendsProgressSubsystem::Get(this);
	const double Saved = Progress ? Progress->GetWorldTime() : -1.0;
	SetSecondsInternal(Saved >= 0.0 ? Saved : GetDefault<UBendsCoreSettings>()->DefaultWorldTime * 3600.0);
}

void UBendsWorldTimeSubsystem::Deinitialize()
{
	bSkipping = false;
	SkipFinished.Unbind();
	WorldTimeChanged.Clear();
	Super::Deinitialize();
}

void UBendsWorldTimeSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// 1. 早送り
	if (bSkipping)
	{
		SkipElapsed += DeltaTime;
		const float Alpha = SkipDuration > 0.f ? FMath::Clamp(SkipElapsed / SkipDuration, 0.f, 1.f) : 1.f;
		const float Eased = FMath::InterpEaseInOut(0.f, 1.f, Alpha, 2.f);
		SetSecondsInternal(SkipFrom + SkipDelta * Eased);

		if (Alpha >= 1.f)
		{
			FinishSkip();
		}
		return;
	}

	// 2. 作戦の時計に合わせる
	if (const UBendsOperationClock* Clock = GetFollowedClock())
	{
		SetSecondsInternal(Clock->GetSeconds());
		return;
	}

	// 3. 自分で進む
	const float Scale = GetScale();
	if (Scale > 0.f)
	{
		SetSecondsInternal(Seconds + DeltaTime * Scale);
	}
}

void UBendsWorldTimeSubsystem::SetHours(float Hours)
{
	SetSecondsInternal(Hours * 3600.0);
}

bool UBendsWorldTimeSubsystem::IsInWindow(float FromHours, float ToHours) const
{
	const double From = FromHours * 3600.0;
	const double To = ToHours * 3600.0;

	if (From < To)
	{
		return Seconds >= From && Seconds < To;
	}
	if (From > To)
	{
		// 日付をまたぐ（22 → 4）
		return Seconds >= From || Seconds < To;
	}
	return false;
}

void UBendsWorldTimeSubsystem::SkipTo(float Hours, float Duration, FSimpleDelegate OnFinished)
{
	SkipFinished = MoveTemp(OnFinished);

	// 戻さない。次にその時刻が来るところまで進める
	const double Target = Hours * 3600.0;
	const double Delta = FMath::Fmod(Target - Seconds + BendsWorldTime::DaySeconds, BendsWorldTime::DaySeconds);

	UE_LOG(LogBends, Log, TEXT("[WorldTime] Skip %.2f -> %.2f (%.1f h)"), GetHours(), Hours, Delta / 3600.0);

	if (Duration <= 0.f || Delta <= 0.0)
	{
		SetSecondsInternal(Seconds + Delta);
		FinishSkip();
		return;
	}

	bSkipping = true;
	SkipFrom = Seconds;
	SkipDelta = Delta;
	SkipDuration = Duration;
	SkipElapsed = 0.f;
}

void UBendsWorldTimeSubsystem::FinishSkip()
{
	bSkipping = false;

	// 先に空にする（コールバックの中で次の早送りを始められるように）
	FSimpleDelegate Finished = MoveTemp(SkipFinished);
	SkipFinished.Unbind();
	Finished.ExecuteIfBound();
}

float UBendsWorldTimeSubsystem::GetScale() const
{
	const UBendsEpisodeSubsystem* Episodes = UBendsEpisodeSubsystem::Get(this);
	const UBendsEpisodeRule* Rule = Episodes ? Episodes->GetActiveRule() : nullptr;
	const UBendsEpisodeDefinition* Definition = Rule ? Rule->GetDefinition() : nullptr;

	if (Definition && Definition->Environment.WorldTimeScale >= 0.f)
	{
		return Definition->Environment.WorldTimeScale;
	}
	return GetDefault<UBendsCoreSettings>()->WorldTimeScale;
}

const UBendsOperationClock* UBendsWorldTimeSubsystem::GetFollowedClock() const
{
	const UBendsEpisodeSubsystem* Episodes = UBendsEpisodeSubsystem::Get(this);
	const UBendsEpisodeRule* Rule = Episodes ? Episodes->GetActiveRule() : nullptr;
	const UBendsEpisodeDefinition* Definition = Rule ? Rule->GetDefinition() : nullptr;
	if (!Definition || !Definition->Environment.bFollowOperationClock)
	{
		return nullptr;
	}

	const UBendsOperationClock* Clock = Rule->GetClock();
	return (Clock && Clock->IsRunning() && !Clock->IsPaused()) ? Clock : nullptr;
}

void UBendsWorldTimeSubsystem::SetSecondsInternal(double NewSeconds)
{
	double Wrapped = FMath::Fmod(NewSeconds, BendsWorldTime::DaySeconds);
	if (Wrapped < 0.0)
	{
		Wrapped += BendsWorldTime::DaySeconds;
	}

	if (FMath::IsNearlyEqual(Wrapped, Seconds) && Seconds != 0.0)
	{
		return;
	}
	Seconds = Wrapped;

	// 保存に入るように、進行にも書いておく
	if (UBendsProgressSubsystem* Progress = UBendsProgressSubsystem::Get(this))
	{
		Progress->SetWorldTime(Seconds);
	}

	WorldTimeChanged.Broadcast(GetHours());
}

