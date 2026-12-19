// Copyright 2022 wevet works All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "World/BendsWeatherTypes.h"
#include "BendsWeatherSubsystem.generated.h"

class UBendsEpisodeRule;

DECLARE_MULTICAST_DELEGATE_TwoParams(FBendsWeatherChanged, EBendsWeather /*Weather*/, float /*TransitionTime*/);

/**
 * 今の天気。空は OnWeatherChanged を受けて合わせる（Velours の ASkyActor）。
 * - 天気が変わるのは、エピソード（本筋・サブ）を始めたときだけ。定義の Environment.Weather にする（Keep なら変えない）
 * - 終わったあとは戻さない。次のエピソードが始まるまで、その天気のまま時間が進む
 */
UCLASS()
class BENDSCORE_API UBendsWeatherSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static UBendsWeatherSubsystem* Get(const UObject* WorldContext);

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	// Keep：まだ決まっていない（空はレベルに置いた設定のまま）
	EBendsWeather GetWeather() const { return Weather; }

	// Keep は無視する
	void SetWeather(EBendsWeather NewWeather, float TransitionTime = 0.f);

	FBendsWeatherChanged& OnWeatherChanged() { return WeatherChanged; }

private:
	void HandleEpisodeStarted(UBendsEpisodeRule* Rule);

	EBendsWeather Weather = EBendsWeather::Keep;
	FBendsWeatherChanged WeatherChanged;
	FDelegateHandle StartedHandle;
};

