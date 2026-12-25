// Copyright 2022 wevet works All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "World/BendsWeatherTypes.h"
#include "World/BendsEnvironmentTypes.h"
#include "WeatherActor.generated.h"

UCLASS()
class VELOURS_API AWeatherActor : public AActor
{
	GENERATED_BODY()
	
public:	
	AWeatherActor();
	virtual void Tick(float DeltaTime) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

protected:
	virtual void BeginPlay() override;

	// 環境（天気と、環境の表の値）を空に渡す。
	// BP で Weather から UDW のプリセットを選び、State.Values にある値だけ上書きして（必要なら clamp）、Change Weather を呼ぶ
	UFUNCTION(BlueprintImplementableEvent, Category = "WeatherActor")
	void BP_SetEnvironment(const FBendsEnvironmentState& State, float TransitionTime);

private:
	void HandleEnvironmentChanged(const FBendsEnvironmentState& State, float TransitionTime);
	FDelegateHandle EnvironmentHandle;
};
