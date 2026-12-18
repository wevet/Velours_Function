// Copyright 2022 wevet works All Rights Reserved.

#include "Interaction/BendsInteractionEffect.h"
#include "Interaction/BendsInteractableComponent.h"
#include "Episode/BendsEpisodeSubsystem.h"
#include "Episode/BendsEpisodeDefinition.h"
#include "Episode/BendsEpisodeRule.h"
#include "Look/BendsLookSubsystem.h"

#include "GameFramework/Pawn.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(BendsInteractionEffect)

UBendsEpisodeRule* UBendsInteractionEffect::GetRule(const FBendsInteractionContext& Context)
{
	const UObject* WorldContext = Context.Interactable ? static_cast<const UObject*>(Context.Interactable) : Context.Instigator;
	return UBendsEpisodeSubsystem::FindActiveRule(WorldContext);
}

void UBendsInteractionEffect_Objective::Execute(const FBendsInteractionContext& Context)
{
	if (UBendsEpisodeRule* Rule = GetRule(Context))
	{
		Rule->NotifyObjective(Objective);
	}
}

void UBendsInteractionEffect_Flag::Execute(const FBendsInteractionContext& Context)
{
	if (UBendsEpisodeRule* Rule = GetRule(Context))
	{
		Rule->AddFlag(Flag, Delta);
	}
}

void UBendsInteractionEffect_Trigger::Execute(const FBendsInteractionContext& Context)
{
	if (UBendsEpisodeRule* Rule = GetRule(Context))
	{
		FBendsTriggerContext TriggerContext;
		TriggerContext.Instigator = Context.Instigator;
		TriggerContext.Target = Context.Target;
		TriggerContext.TargetName = TargetName;
		TriggerContext.ViewMode = Context.ViewMode;
		Rule->SendTrigger(Trigger, TriggerContext);
	}
}

void UBendsInteractionEffect_ResolveHold::Execute(const FBendsInteractionContext& Context)
{
	if (UBendsEpisodeRule* Rule = GetRule(Context))
	{
		Rule->ResolveHold(HoldTag);
	}
}

void UBendsInteractionEffect_StartSubEpisode::Execute(const FBendsInteractionContext& Context)
{
	const UObject* WorldContext = Context.Interactable ? static_cast<const UObject*>(Context.Interactable) : Context.Instigator;
	UBendsEpisodeSubsystem* Episodes = UBendsEpisodeSubsystem::Get(WorldContext);
	const UBendsEpisodeDefinition* Definition = Episode.LoadSynchronous();
	if (Episodes && Definition)
	{
		Episodes->StartSubEpisode(Definition);
	}
}

void UBendsInteractionEffect_Look::Execute(const FBendsInteractionContext& Context)
{
	if (UBendsLookSubsystem* Subsystem = UBendsLookSubsystem::Get(Context.Instigator))
	{
		Subsystem->Look(Context.Instigator, Preset, Context.Target, Duration);
	}
}

