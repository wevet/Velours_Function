// Copyright 2022 wevet works All Rights Reserved.


#include "Character/VBaseHuman.h"
#include "Component/WvSkeletalMeshComponent.h"
#include "VMetaHumanVisualActor.h"

#include "Components/CapsuleComponent.h"
#include "Components/ChildActorComponent.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(VBaseHuman)

AVBaseHuman::AVBaseHuman(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{

	CapsuleComponent = ObjectInitializer.CreateDefaultSubobject<UCapsuleComponent>(this, ABasePawn::CapsuleComponentName);
	CapsuleComponent->InitCapsuleSize(30.0f, 86.0f);

	CapsuleComponent->SetCollisionProfileName(ABasePawn::CapsuleCollisionProfileName);

	CapsuleComponent->CanCharacterStepUpOn = ECB_No;
	CapsuleComponent->SetShouldUpdatePhysicsVolume(false);
	CapsuleComponent->SetCanEverAffectNavigation(false);
	CapsuleComponent->bDynamicObstacle = false;

	CapsuleComponent->SetLineThickness(0.5f);
	RootComponent = CapsuleComponent;


	SkeletalMeshComponent = ObjectInitializer.CreateDefaultSubobject<UWvSkeletalMeshComponent>(this, ABasePawn::MeshComponentName);
	SkeletalMeshComponent->SetupAttachment(CapsuleComponent);
	SkeletalMeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SkeletalMeshComponent->CanCharacterStepUpOn = ECanBeCharacterBase::ECB_Owner;
	SkeletalMeshComponent->SetCollisionProfileName(ABasePawn::MeshCollisionProfileName);
	SkeletalMeshComponent->ComponentTags.AddUnique(ABasePawn::MeshTagName);
	SkeletalMeshComponent->PhysicsTransformUpdateMode = EPhysicsTransformUpdateMode::ComponentTransformIsKinematic;

	DialogueParticipantComponent = ObjectInitializer.CreateDefaultSubobject<UDialogueParticipantComponent>(this, TEXT("DialogueParticipant"));

}

void AVBaseHuman::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

void AVBaseHuman::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
}

#if WITH_EDITOR
void AVBaseHuman::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);
}
#endif


void AVBaseHuman::BeginPlay()
{
	Super::BeginPlay();
}

void AVBaseHuman::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);
}

UWvSkeletalMeshComponent* AVBaseHuman::GetWvSkeletalMeshComponent() const
{
	return SkeletalMeshComponent;
}

FGameplayTag AVBaseHuman::GetDialogueSpeakerTag() const
{
	return HumanNameTag;
}

AActor* AVBaseHuman::GetVisualActor() const
{
	TArray<UActorComponent*> Components = GetComponentsByTag(UChildActorComponent::StaticClass(), VisualOverrideTag);
	for (UActorComponent* Component : Components)
	{
		if (const UChildActorComponent* ChildActor = Cast<UChildActorComponent>(Component))
		{
			if (AActor* Actor = ChildActor->GetChildActor())
			{
				return Actor;
			}
		}
	}
	return nullptr;
}

AVMetaHumanVisualActor* AVBaseHuman::GetMetaHumanVisualActor() const
{
	if (AVMetaHumanVisualActor* MH = Cast<AVMetaHumanVisualActor>(GetVisualActor()))
	{
		return MH;
	}
	return nullptr;
}

USkeletalMeshComponent* AVBaseHuman::GetVisualizeMesh() const
{
	if (AVMetaHumanVisualActor* MHA = GetMetaHumanVisualActor())
	{
		return MHA->GetMainMesh();
	}

	return SkeletalMeshComponent;
}


void AVBaseHuman::OnRagdoll()
{
	if (auto MH = GetMetaHumanVisualActor())
	{
		MH->SetRagdollTick(true);
	}
}

void AVBaseHuman::OnUnRagdoll()
{
	if (auto MH = GetMetaHumanVisualActor())
	{
		MH->SetRagdollTick(false);
	}
}

