// Copyright 2022 wevet works All Rights Reserved.


#include "Level/SkyActor.h"
#include "Level/FieldInstanceSubsystem.h"
#include "World/BendsWorldTimeSubsystem.h"
#include "World/BendsEnvironmentSubsystem.h"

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
		BP_SetTimeOfDay(ToSkyTimeOfDay(WorldTime->GetHours()));
	}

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

void ASkyActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UBendsWorldTimeSubsystem* WorldTime = UBendsWorldTimeSubsystem::Get(this))
	{
		WorldTime->OnWorldTimeChanged().Remove(WorldTimeHandle);
	}

	WorldTimeHandle.Reset();
	
	if (UBendsEnvironmentSubsystem* Environment = UBendsEnvironmentSubsystem::Get(this))
	{
		Environment->OnEnvironmentChanged().Remove(EnvironmentHandle);
	}
	EnvironmentHandle.Reset();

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

void ASkyActor::HandleEnvironmentChanged(const FBendsEnvironmentState& State, float TransitionTime)
{
	BP_SetEnvironment(State, TransitionTime);
}

float ASkyActor::ToSkyTimeOfDay(float Hours)
{
	// 24 時は 0 時（UDS は 2400 と 0 が同じ）
	const float Wrapped = FMath::Fmod(FMath::Fmod(Hours, 24.f) + 24.f, 24.f);
	return Wrapped * 100.f;
}

