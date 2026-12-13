// Copyright 2022 wevet works All Rights Reserved.

#include "Beat/BendsBeatListenerComponent.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(BendsBeatListenerComponent)

UBendsBeatListenerComponent::UBendsBeatListenerComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UBendsBeatListenerComponent::BeginPlay()
{
	Super::BeginPlay();

	if (UBendsBeatSubsystem* BeatSubsystem = UBendsBeatSubsystem::Get(this))
	{
		BeatSubsystem->RegisterListener(this);
	}
}

void UBendsBeatListenerComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UBendsBeatSubsystem* BeatSubsystem = UBendsBeatSubsystem::Get(this))
	{
		BeatSubsystem->UnregisterListener(this);
	}
	Super::EndPlay(EndPlayReason);
}

bool UBendsBeatListenerComponent::Accepts(const FBendsBeatActionContext& Context) const
{
	if (!ListenerId.IsNone() && Context.Param != ListenerId)
	{
		return false;
	}
	return Context.Tag.MatchesAny(Actions);
}

void UBendsBeatListenerComponent::ReceiveAction(const FBendsBeatActionContext& Context)
{
	HandleAction(Context);
	NativeAction.Broadcast(Context);
	OnBeatAction.Broadcast(Context);
}

void UBendsBeatListenerComponent::FinishAction(FGameplayTag Tag, FName Param)
{
	if (UBendsBeatSubsystem* BeatSubsystem = UBendsBeatSubsystem::Get(this))
	{
		BeatSubsystem->FinishAction(Tag, Param);
	}
}

