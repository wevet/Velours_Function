// Copyright 2022 wevet works All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "World/BendsWeatherTypes.h"
#include "SkyActor.generated.h"

UCLASS()
class VELOURS_API ASkyActor : public AActor
{
	GENERATED_BODY()
	
public:	
	ASkyActor();
	virtual void Tick(float DeltaTime) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UFUNCTION(BlueprintImplementableEvent, BlueprintCallable, Category = "SkyActor")
	void BP_SetAnimateTimeOfDay(const bool bIsEnable);

	UFUNCTION(BlueprintImplementableEvent, BlueprintCallable, Category = "SkyActor")
	void BP_ChangeToPostProcess(const bool bIsDay);

	// World time hours 0 to 24 passed to the sky via Blueprint (for Ultra Dynamic Sky, set Time of Day to Hours * 100)
	UFUNCTION(BlueprintImplementableEvent, Category = "SkyActor")
	void BP_SetTimeOfDay(float Hours);

	UFUNCTION(BlueprintImplementableEvent, Category = "SkyActor")
	void BP_SetWeather(EBendsWeather Weather, float TransitionTime);

	void ChangeToPostProcess(const bool bIsDay);


protected:
	virtual void BeginPlay() override;

	void HandleWorldTimeChanged(float Hours);
	FDelegateHandle WorldTimeHandle;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "SkyActor|Config")
	bool bIsForceStopPostProcessEffect{false};

	void HandleWeatherChanged(EBendsWeather Weather, float TransitionTime);
	FDelegateHandle WeatherHandle;
};
