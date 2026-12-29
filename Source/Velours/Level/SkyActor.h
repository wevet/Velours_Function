// Copyright 2022 wevet works All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "World/BendsWeatherTypes.h"
#include "World/BendsEnvironmentTypes.h"
#include "SkyActor.generated.h"

UCLASS()
class VELOURS_API ASkyActor : public AActor
{
	GENERATED_BODY()
	
public:	
	ASkyActor();
	virtual void Tick(float DeltaTime) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

protected:
	virtual void BeginPlay() override;

public:
	UFUNCTION(BlueprintImplementableEvent, BlueprintCallable, Category = "SkyActor")
	void BP_SetAnimateTimeOfDay(const bool bIsEnable);

	UFUNCTION(BlueprintImplementableEvent, BlueprintCallable, Category = "SkyActor")
	void BP_ChangeToPostProcess(const bool bIsDay);

	// World time hours 0 to 24 passed to the sky via Blueprint (for Ultra Dynamic Sky, set Time of Day to Hours * 100)
	UFUNCTION(BlueprintImplementableEvent, Category = "SkyActor")
	void BP_SetTimeOfDay(float Hours);

	// 環境（天気と、環境の表の値）を空に渡す。
	// BP で Weather から UDW のプリセットを選び、State.Values にある値だけ上書きして（必要なら clamp）、Change Weather を呼ぶ
	UFUNCTION(BlueprintImplementableEvent, Category = "SkyActor")
	void BP_SetEnvironment(const FBendsEnvironmentState& State, float TransitionTime);

	void ChangeToPostProcess(const bool bIsDay);

	// Bends の世界の時刻（時。0〜24）を UDS の Time of Day（0〜2400）にする
	static float ToSkyTimeOfDay(float Hours);


protected:

	void HandleWorldTimeChanged(float Hours);
	FDelegateHandle WorldTimeHandle;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "SkyActor|Config")
	bool bIsForceStopPostProcessEffect{false};

	void HandleEnvironmentChanged(const FBendsEnvironmentState& State, float TransitionTime);
	FDelegateHandle EnvironmentHandle;
};
