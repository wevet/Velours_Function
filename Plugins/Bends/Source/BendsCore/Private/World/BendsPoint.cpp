// Copyright 2022 wevet works All Rights Reserved.

#include "World/BendsPoint.h"
#include "World/BendsPointSubsystem.h"
#include "Components/WorldPartitionStreamingSourceComponent.h"
#include "Components/ArrowComponent.h"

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

