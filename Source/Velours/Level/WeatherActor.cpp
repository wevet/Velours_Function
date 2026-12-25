// Copyright 2022 wevet works All Rights Reserved.


#include "Level/WeatherActor.h"
#include "Level/FieldInstanceSubsystem.h"
#include "World/BendsWorldTimeSubsystem.h"
#include "World/BendsEnvironmentSubsystem.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(WeatherActor)

AWeatherActor::AWeatherActor()
{
	PrimaryActorTick.bCanEverTick = true;
}

void AWeatherActor::BeginPlay()
{
	Super::BeginPlay();

	UFieldInstanceSubsystem::Get()->SetWeatherActor(this);

	if (UBendsEnvironmentSubsystem* Environment = UBendsEnvironmentSubsystem::Get(this))
	{
		EnvironmentHandle = Environment->OnEnvironmentChanged().AddUObject(this, &ThisClass::HandleEnvironmentChanged);

		// 空が読み込まれる前に決まった環境も、すぐに合わせる（まだ決まっていなければ触らない）
		if (Environment->GetState().IsSet())
		{
			BP_SetEnvironment(Environment->GetState(), 0.f);
		}
	}
}

void AWeatherActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{

	if (UBendsEnvironmentSubsystem* Environment = UBendsEnvironmentSubsystem::Get(this))
	{
		Environment->OnEnvironmentChanged().Remove(EnvironmentHandle);
	}
	EnvironmentHandle.Reset();

	Super::EndPlay(EndPlayReason);
}

void AWeatherActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

void AWeatherActor::HandleEnvironmentChanged(const FBendsEnvironmentState& State, float TransitionTime)
{
	BP_SetEnvironment(State, TransitionTime);
}


