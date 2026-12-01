// Copyright 2022 wevet works All Rights Reserved.

#include "AnimGraphNode_WvWeaponBodyAdjust.h"

#define LOCTEXT_NAMESPACE "AnimGraphNode_WvWeaponBodyAdjust"

UAnimGraphNode_WvWeaponBodyAdjust::UAnimGraphNode_WvWeaponBodyAdjust(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

FText UAnimGraphNode_WvWeaponBodyAdjust::GetControllerDescription() const
{
	return LOCTEXT("WeaponBodyAdjust", "Wv Weapon Body Adjust");
}

FText UAnimGraphNode_WvWeaponBodyAdjust::GetTooltipText() const
{
	return LOCTEXT("WeaponBodyAdjustTooltip",
		"Lean -> Curve-based weapon offset -> Spine pitch, applied in order (Kinemation IK_Main 3-5).");
}

FText UAnimGraphNode_WvWeaponBodyAdjust::GetNodeTitle(ENodeTitleType::Type TitleType) const
{
	return GetControllerDescription();
}

#undef LOCTEXT_NAMESPACE

