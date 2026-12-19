// Copyright 2022 wevet works All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "World/BendsWeatherTypes.h"
#include "BendsWeatherSubsystem.generated.h"

class UBendsEpisodeRule;
enum class EBendsEpisodeResult : uint8;

DECLARE_MULTICAST_DELEGATE_TwoParams(FBendsWeatherChanged, EBendsWeather /*Weather*/, float /*TransitionTime*/);

/**
 * 今の天気。空は OnWeatherChanged を受けて合わせる（Velours の ASkyActor）。
 * - エピソードが始まったら、定義の Environment.Weather にする（Keep なら変えない）
 * - サブが終わったら、本筋の天気に戻す
 */
UCLASS()
class BENDSCORE_API UBendsWeatherSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static UBendsWeatherSubsystem* Get(const UObject* WorldContext);

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	EBendsWeather GetWeather() const { return Weather; }

	// Keep は無視する
	void SetWeather(EBendsWeather NewWeather, float TransitionTime = 0.f);

	FBendsWeatherChanged& OnWeatherChanged() { return WeatherChanged; }

private:
	void HandleEpisodeStarted(UBendsEpisodeRule* Rule);
	void HandleEpisodeFinished(UBendsEpisodeRule* Rule, EBendsEpisodeResult Result);
	void ApplyEpisodeWeather(const UBendsEpisodeRule* Rule);

	EBendsWeather Weather = EBendsWeather::Clear_Skies;
	FBendsWeatherChanged WeatherChanged;
	FDelegateHandle StartedHandle;
	FDelegateHandle FinishedHandle;
};

