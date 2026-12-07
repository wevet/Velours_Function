// Copyright 2022 wevet works All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Units/RigUnit.h"
#include "Rigs/RigHierarchyCache.h"
#include "RigUnit_WvGripAlign.generated.h"

USTRUCT(meta = (DisplayName = "Wv Grip Align", Category = "Wv|Hierarchy", Keywords = "Grip,Gun,Align,Weapon", NodeColor = "0.0 1.0 1.0"))
struct QUADRUPEDIK_API FRigUnit_WvGripAlign : public FRigUnitMutable
{
	GENERATED_BODY()

	FRigUnit_WvGripAlign()
	{
		AnchorItem = FRigElementKey(TEXT("hand_r"), ERigElementType::Bone);
		IKHandItem = FRigElementKey(TEXT("ik_hand_r"), ERigElementType::Bone);
		GunItem    = FRigElementKey(TEXT("ik_hand_gun"), ERigElementType::Bone);
		Weight = 1.f;
		bPropagateToChildren = true;
		AlignedTransform = FTransform::Identity;
		GripOffset = FTransform::Identity;
	}

	RIGVM_METHOD()
	virtual void Execute() override;

	UPROPERTY(meta = (Input, ExpandByDefault))
	FRigElementKey AnchorItem;

	UPROPERTY(meta = (Input, ExpandByDefault))
	FRigElementKey IKHandItem;

	UPROPERTY(meta = (Input, ExpandByDefault))
	FRigElementKey GunItem;

	UPROPERTY(meta = (Input, ClampMin = "0.0", ClampMax = "1.0", UIMin = "0.0", UIMax = "1.0"))
	float Weight;

	UPROPERTY(meta = (Input))
	bool bPropagateToChildren;

	UPROPERTY(meta = (Output))
	FTransform AlignedTransform;

	UPROPERTY(meta = (Output))
	FTransform GripOffset;

	// AnchorBone空間での補正
	UPROPERTY(meta = (Input))
	FTransform HandSpaceAdjust = FTransform::Identity;

	UPROPERTY(transient)
	FCachedRigElement CachedAnchor;

	UPROPERTY(transient)
	FCachedRigElement CachedIKHand;

	UPROPERTY(transient)
	FCachedRigElement CachedGun;
};

