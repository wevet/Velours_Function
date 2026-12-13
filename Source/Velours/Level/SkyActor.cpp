// Copyright 2022 wevet works All Rights Reserved.


#include "Level/SkyActor.h"
#include "Level/FieldInstanceSubsystem.h"
#include "World/BendsWorldTimeSubsystem.h"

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
		// ‹ó‚ÌŽž‚Í Bends ‚Ì¢ŠE‚ÌŽž‚É‡‚í‚¹‚éi‹ó‚Ì‘¤‚Å‚Í“®‚©‚³‚È‚¢j
		BP_SetAnimateTimeOfDay(false);
		WorldTimeHandle = WorldTime->OnWorldTimeChanged().AddUObject(this, &ThisClass::HandleWorldTimeChanged);
		BP_SetTimeOfDay(WorldTime->GetHours());
	}
}

void ASkyActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UBendsWorldTimeSubsystem* WorldTime = UBendsWorldTimeSubsystem::Get(this))
	{
		WorldTime->OnWorldTimeChanged().Remove(WorldTimeHandle);
	}
	WorldTimeHandle.Reset();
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


