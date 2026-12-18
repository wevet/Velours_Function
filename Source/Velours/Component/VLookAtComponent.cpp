// Copyright 2022 wevet works All Rights Reserved.

#include "Component/VLookAtComponent.h"
#include "Component/LocomotionComponent.h"
#include "Character/BasePawn.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(VLookAtComponent)

void UVLookAtComponent::BeginPlay()
{
	Super::BeginPlay();
	Pawn = Cast<ABasePawn>(GetOwner());
}

FVector UVLookAtComponent::GetEyeLocation() const
{
	FVector Point;
	if (const ABasePawn* P = Pawn.Get(); P && P->GetLookAtPoint(Point))
	{
		return Point;
	}
	return Super::GetEyeLocation();
}

FRotator UVLookAtComponent::GetHeadRotation() const
{
	ABasePawn* P = Pawn.Get();
	if (P && !P->IsPlayerControlled())
	{
		if (ULocomotionComponent* Locomotion = P->GetLocomotionComponent())
		{
			return Locomotion->GetLocomotionEssencialVariables().LookingRotation;
		}
	}
	return Super::GetHeadRotation();
}

bool UVLookAtComponent::ApplyHead(const FVector& TargetPoint, const FBendsLookHeadSettings& Settings, float DeltaTime)
{
	ABasePawn* P = Pawn.Get();
	if (!P || P->IsPlayerControlled())
	{
		return Super::ApplyHead(TargetPoint, Settings, DeltaTime);
	}

	ULocomotionComponent* Locomotion = P->GetLocomotionComponent();
	if (!Locomotion)
	{
		return true;
	}

	Locomotion->SetDirectedLook(TargetPoint, Settings.InterpSpeed);

	const FRotator Desired = (TargetPoint - P->GetPawnViewLocation()).Rotation();
	const FRotator Current = Locomotion->GetLocomotionEssencialVariables().LookingRotation;
	return AngleBetween(Current, Desired) <= Settings.AcquireAngle;
}

void UVLookAtComponent::ClearHead()
{
	if (ABasePawn* P = Pawn.Get())
	{
		if (ULocomotionComponent* Locomotion = P->GetLocomotionComponent())
		{
			Locomotion->ClearDirectedLook();
		}
	}
	Super::ClearHead();
}

