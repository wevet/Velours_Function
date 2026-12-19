// Copyright 2022 wevet works All Rights Reserved.

#include "World/BendsWeatherSubsystem.h"
#include "Episode/BendsEpisodeSubsystem.h"
#include "Episode/BendsEpisodeRule.h"
#include "Episode/BendsEpisodeDefinition.h"
#include "BendsCore.h"
#include "Engine/World.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(BendsWeatherSubsystem)

UBendsWeatherSubsystem* UBendsWeatherSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	return World ? World->GetSubsystem<UBendsWeatherSubsystem>() : nullptr;
}

void UBendsWeatherSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	// エピソードが始まる前に登録しておく
	if (UBendsEpisodeSubsystem* Episodes = Collection.InitializeDependency<UBendsEpisodeSubsystem>())
	{
		StartedHandle = Episodes->OnEpisodeStarted().AddUObject(this, &ThisClass::HandleEpisodeStarted);
		FinishedHandle = Episodes->OnEpisodeFinished().AddUObject(this, &ThisClass::HandleEpisodeFinished);
	}
}

void UBendsWeatherSubsystem::Deinitialize()
{
	if (UBendsEpisodeSubsystem* Episodes = UBendsEpisodeSubsystem::Get(this))
	{
		Episodes->OnEpisodeStarted().Remove(StartedHandle);
		Episodes->OnEpisodeFinished().Remove(FinishedHandle);
	}
	WeatherChanged.Clear();
	Super::Deinitialize();
}

void UBendsWeatherSubsystem::SetWeather(EBendsWeather NewWeather, float TransitionTime)
{
	if (NewWeather == EBendsWeather::Keep || NewWeather == Weather)
	{
		return;
	}

	Weather = NewWeather;
	UE_LOG(LogBends, Log, TEXT("[Weather] %s (%.1fs)"), *UEnum::GetValueAsString(Weather), TransitionTime);
	WeatherChanged.Broadcast(Weather, TransitionTime);
}

void UBendsWeatherSubsystem::ApplyEpisodeWeather(const UBendsEpisodeRule* Rule)
{
	const UBendsEpisodeDefinition* Definition = Rule ? Rule->GetDefinition() : nullptr;
	if (Definition)
	{
		SetWeather(Definition->Environment.Weather, Definition->Environment.WeatherTransitionTime);
	}
}

void UBendsWeatherSubsystem::HandleEpisodeStarted(UBendsEpisodeRule* Rule)
{
	ApplyEpisodeWeather(Rule);
}

void UBendsWeatherSubsystem::HandleEpisodeFinished(UBendsEpisodeRule* Rule, EBendsEpisodeResult Result)
{
	// サブが終わったら、本筋の天気に戻す
	const UBendsEpisodeSubsystem* Episodes = UBendsEpisodeSubsystem::Get(this);
	UBendsEpisodeRule* Main = Episodes ? Episodes->GetMainRule() : nullptr;
	if (Main && Rule != Main)
	{
		ApplyEpisodeWeather(Main);
	}
}

