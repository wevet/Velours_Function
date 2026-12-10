// Copyright 2022 wevet works All Rights Reserved.


#include "Episode/Driver/BendsPhaseDriver.h"
#include "Episode/BendsEpisodeRule.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(BendsPhaseDriver)

void UBendsPhaseDriver::Begin()
{
	bActive = true;
	bResultSent = false;
	bPaused = false;
	OnBegin();
}

void UBendsPhaseDriver::End()
{
	if (!bActive)
	{
		return;
	}
	bActive = false;
	bPaused = false;
	OnEnd();
}

void UBendsPhaseDriver::Pause()
{
	if (!bActive || bPaused)
	{
		return;
	}
	bPaused = true;
	OnPause();
}

void UBendsPhaseDriver::Resume()
{
	if (!bActive || !bPaused)
	{
		return;
	}
	bPaused = false;
	OnResume();
}

void UBendsPhaseDriver::Tick(float DeltaTime)
{
	if (WantsTick())
	{
		OnTick(DeltaTime);
	}
}

void UBendsPhaseDriver::Finish(const FBendsSectionId& NextSection)
{
	if (!bActive || bResultSent)
	{
		return;
	}
	bResultSent = true;

	if (UBendsEpisodeRule* Rule = GetRule())
	{
		Rule->HandleDriverFinished(this, NextSection);
	}
}

void UBendsPhaseDriver::Fail()
{
	if (!bActive || bResultSent)
	{
		return;
	}
	bResultSent = true;

	if (UBendsEpisodeRule* Rule = GetRule())
	{
		Rule->HandleDriverFailed(this);
	}
}

UWorld* UBendsPhaseDriver::GetWorld() const
{
	if (HasAnyFlags(RF_ClassDefaultObject))
	{
		return nullptr;
	}
	const UObject* Outer = GetOuter();
	return Outer ? Outer->GetWorld() : nullptr;
}

UBendsEpisodeRule* UBendsPhaseDriver::GetRule() const
{
	return Cast<UBendsEpisodeRule>(GetOuter());
}

