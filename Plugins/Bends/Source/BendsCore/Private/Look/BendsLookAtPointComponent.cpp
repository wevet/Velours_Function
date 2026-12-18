// Copyright 2022 wevet works All Rights Reserved.

#include "Look/BendsLookAtPointComponent.h"
#include "Look/BendsLookSubsystem.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(BendsLookAtPointComponent)

UBendsLookAtPointComponent::UBendsLookAtPointComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UBendsLookAtPointComponent::BeginPlay()
{
	Super::BeginPlay();

	if (UBendsLookSubsystem* Subsystem = UBendsLookSubsystem::Get(this))
	{
		Subsystem->RegisterPoint(this);
	}
}

void UBendsLookAtPointComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UBendsLookSubsystem* Subsystem = UBendsLookSubsystem::Get(this))
	{
		Subsystem->UnregisterPoint(this);
	}
	Super::EndPlay(EndPlayReason);
}

