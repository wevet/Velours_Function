// Copyright 2022 wevet works All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "AnimGraphNode_SkeletalControlBase.h"
#include "AnimNode_WvWeaponBodyAdjust.h"
#include "AnimGraphNode_WvWeaponBodyAdjust.generated.h"

UCLASS()
class QUADRUPEDIKEDITOR_API UAnimGraphNode_WvWeaponBodyAdjust : public UAnimGraphNode_SkeletalControlBase
{
	GENERATED_UCLASS_BODY()

	UPROPERTY(EditAnywhere, Category = Settings)
	FAnimNode_WvWeaponBodyAdjust Node;

public:
	virtual FText GetNodeTitle(ENodeTitleType::Type TitleType) const override;
	virtual FText GetTooltipText() const override;
	virtual FString GetNodeCategory() const override { return FString("Animation"); }
	virtual FLinearColor GetNodeTitleColor() const override { return FLinearColor(0.f, 1.f, 1.f, 1.f); }
	virtual const FAnimNode_SkeletalControlBase* GetNode() const override { return &Node; }

protected:
	virtual FText GetControllerDescription() const override;
};

