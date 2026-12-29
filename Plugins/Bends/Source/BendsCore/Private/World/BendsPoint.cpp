// Copyright 2022 wevet works All Rights Reserved.

#include "World/BendsPoint.h"
#include "World/BendsPointSubsystem.h"
#include "Components/WorldPartitionStreamingSourceComponent.h"
#include "Components/ArrowComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/TextRenderComponent.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(BendsPoint)

ABendsPoint::ABendsPoint()
{
	PrimaryActorTick.bCanEverTick = false;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	StreamingSource = CreateDefaultSubobject<UWorldPartitionStreamingSourceComponent>(TEXT("StreamingSource"));

#if WITH_EDITORONLY_DATA
	// 遠くのセルにあっても読み込まれるようにする（タグで探すため）
	bIsSpatiallyLoaded = false;

	Arrow = CreateEditorOnlyDefaultSubobject<UArrowComponent>(TEXT("Arrow"));
	if (Arrow)
	{
		Arrow->SetupAttachment(RootComponent);
		Arrow->ArrowSize = 1.5f;
	}

	Capsule = CreateEditorOnlyDefaultSubobject<UCapsuleComponent>(TEXT("Capsule"));
	if (Capsule)
	{
		Capsule->SetupAttachment(RootComponent);
		Capsule->InitCapsuleSize(34.f, 88.f);
		Capsule->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Capsule->SetCanEverAffectNavigation(false);
		Capsule->SetHiddenInGame(true);
		Capsule->bIsEditorOnly = true;
	}

	Label = CreateEditorOnlyDefaultSubobject<UTextRenderComponent>(TEXT("Label"));
	if (Label)
	{
		Label->SetupAttachment(RootComponent);
		Label->SetRelativeLocation(FVector(0.f, 0.f, 120.f));
		Label->SetHorizontalAlignment(EHTA_Center);
		Label->SetVerticalAlignment(EVRTA_TextBottom);
		Label->SetWorldSize(28.f);
		Label->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Label->SetHiddenInGame(true);
		Label->bIsEditorOnly = true;
	}
#endif

}


void ABendsPoint::BeginPlay()
{
	Super::BeginPlay();

	// 普段はストリーミングの元にしない。移動のときだけ有効にする
	if (StreamingSource)
	{
		StreamingSource->DisableStreamingSource();
	}

	if (UBendsPointSubsystem* Points = GetWorld()->GetSubsystem<UBendsPointSubsystem>())
	{
		Points->RegisterPoint(this);
	}
}

void ABendsPoint::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UBendsPointSubsystem* Points = GetWorld()->GetSubsystem<UBendsPointSubsystem>())
	{
		Points->UnregisterPoint(this);
	}
	Super::EndPlay(EndPlayReason);
}


#if WITH_EDITOR
void ABendsPoint::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	UpdateEditorVisuals();
}

void ABendsPoint::UpdateEditorVisuals()
{
	// エピソードは短い名前（Bends.Episode.E1 → E1）
	FString Episode = TEXT("No Episode");
	if (EpisodeTag.IsValid())
	{
		const FString Full = EpisodeTag.ToString();
		int32 Dot = INDEX_NONE;
		Episode = Full.FindLastChar(TEXT('.'), Dot) ? Full.RightChop(Dot + 1) : Full;
	}

	// セクションで色を分ける（Start 緑、Phase 黄、End 青、タグなし 赤）
	FColor Color = FColor(255, 210, 60);
	if (!EpisodeTag.IsValid())
	{
		Color = FColor(255, 60, 60);
	}
	else if (Section == FBendsSectionId::MakeStart())
	{
		Color = FColor(80, 230, 120);
	}
	else if (Section == FBendsSectionId::MakeEnd())
	{
		Color = FColor(90, 160, 255);
	}

	if (Label)
	{
		Label->SetText(FText::FromString(FString::Printf(TEXT("%s | %s | %d"), *Episode, *Section.ToString(), PointIndex)));
		Label->SetTextRenderColor(Color);
	}

	if (Capsule)
	{
		Capsule->ShapeColor = Color;
		Capsule->MarkRenderStateDirty();
	}
}
#endif

