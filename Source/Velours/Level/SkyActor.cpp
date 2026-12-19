// Copyright 2022 wevet works All Rights Reserved.


#include "Level/SkyActor.h"
#include "Level/FieldInstanceSubsystem.h"
#include "World/BendsWorldTimeSubsystem.h"
#include "World/BendsWeatherSubsystem.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(SkyActor)

ASkyActor::ASkyActor()
{
	PrimaryActorTick.bCanEverTick = true;

}

void ASkyActor::BeginPlay()
{
	Super::BeginPlay();

	UFieldInstanceSubsystem::Get()->SetSkyActor(this);

	if (UBendsWorldTimeSubsystem* WorldTime = UBendsWorldTimeSubsystem::Get(this))
	{
		// 空の時刻は Bends の世界の時刻に合わせる（空の側では動かさない）
		BP_SetAnimateTimeOfDay(false);
		WorldTimeHandle = WorldTime->OnWorldTimeChanged().AddUObject(this, &ThisClass::HandleWorldTimeChanged);
		BP_SetTimeOfDay(WorldTime->GetHours());
	}

	if (UBendsWeatherSubsystem* WeatherSubsystem = UBendsWeatherSubsystem::Get(this))
	{
		WeatherHandle = WeatherSubsystem->OnWeatherChanged().AddUObject(this, &ThisClass::HandleWeatherChanged);

		// 空が読み込まれる前に決まった天気も、すぐに合わせる（まだ決まっていなければ触らない）
		if (WeatherSubsystem->GetWeather() != EBendsWeather::Keep)
		{
			BP_SetWeather(WeatherSubsystem->GetWeather(), 0.f);
		}
	}
}

void ASkyActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UBendsWorldTimeSubsystem* WorldTime = UBendsWorldTimeSubsystem::Get(this))
	{
		WorldTime->OnWorldTimeChanged().Remove(WorldTimeHandle);
	}

	WorldTimeHandle.Reset();
	
	if (UBendsWeatherSubsystem* WeatherSubsystem = UBendsWeatherSubsystem::Get(this))
	{
		WeatherSubsystem->OnWeatherChanged().Remove(WeatherHandle);
	}

	WeatherHandle.Reset();

	Super::EndPlay(EndPlayReason);
}

void ASkyActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

void ASkyActor::ChangeToPostProcess(const bool bIsDay)
{
	BP_ChangeToPostProcess(bIsDay);
}

void ASkyActor::HandleWorldTimeChanged(float Hours)
{
	BP_SetTimeOfDay(Hours);
}

void ASkyActor::HandleWeatherChanged(EBendsWeather Weather, float TransitionTime)
{
	BP_SetWeather(Weather, TransitionTime);
}



