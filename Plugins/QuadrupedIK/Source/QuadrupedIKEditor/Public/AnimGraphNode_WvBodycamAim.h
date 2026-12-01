// Copyright 2022 wevet works All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "AnimGraphNode_SkeletalControlBase.h"
#include "AnimNode_WvBodycamAim.h"
#include "AnimGraphNode_WvBodycamAim.generated.h"

UCLASS()
class QUADRUPEDIKEDITOR_API UAnimGraphNode_WvBodycamAim : public UAnimGraphNode_SkeletalControlBase
{
	GENERATED_UCLASS_BODY()

	UPROPERTY(EditAnywhere, Category = Settings)
	FAnimNode_WvBodycamAim Node;

public:
	virtual FText GetNodeTitle(ENodeTitleType::Type TitleType) const override;

	virtual FText GetTooltipText() const override;

	virtual FString GetNodeCategory() const override 
	{
		return FString("Animation"); 
	}

	virtual FLinearColor GetNodeTitleColor() const override 
	{
		return FLinearColor(1.f, 0.f, 0.f, 1.f); 
	}

	virtual const FAnimNode_SkeletalControlBase* GetNode() const override
	{
		return &Node; 
	}

	virtual void ValidateAnimNodeDuringCompilation(USkeleton* ForSkeleton, FCompilerResultsLog& MessageLog) override;

protected:
	virtual FText GetControllerDescription() const override;
};

