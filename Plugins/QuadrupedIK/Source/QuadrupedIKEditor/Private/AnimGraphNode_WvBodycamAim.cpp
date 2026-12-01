// Copyright 2022 wevet works All Rights Reserved.

#include "AnimGraphNode_WvBodycamAim.h"
#include "Kismet2/CompilerResultsLog.h"

#define LOCTEXT_NAMESPACE "AnimGraphNode_WvBodycamAim"

#include UE_INLINE_GENERATED_CPP_BY_NAME(AnimGraphNode_WvBodycamAim)

UAnimGraphNode_WvBodycamAim::UAnimGraphNode_WvBodycamAim(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{

}

FText UAnimGraphNode_WvBodycamAim::GetControllerDescription() const
{
	return LOCTEXT("BodycamAim", "Wv Bodycam Aim");
}

FText UAnimGraphNode_WvBodycamAim::GetTooltipText() const
{
	return LOCTEXT("BodycamAimTooltip",
		"Distributes the view offset (SpineOffset) over the spine bones, "
		"then rotates the gun bone around the pivot by the aim offset (HandOffset). "
		"Place before the hand Two Bone IK.");
}

FText UAnimGraphNode_WvBodycamAim::GetNodeTitle(ENodeTitleType::Type TitleType) const
{
	return GetControllerDescription();
}

void UAnimGraphNode_WvBodycamAim::ValidateAnimNodeDuringCompilation(USkeleton* ForSkeleton, FCompilerResultsLog& MessageLog)
{
	if (ForSkeleton)
	{
		const FReferenceSkeleton& RefSkel = ForSkeleton->GetReferenceSkeleton();

		auto Check = [&](const FBoneReference& Ref, const TCHAR* Label)
		{
			if (Ref.BoneName != NAME_None && RefSkel.FindBoneIndex(Ref.BoneName) == INDEX_NONE)
			{
				MessageLog.Warning(*FText::Format(
					LOCTEXT("MissingBone", "@@ - {0} '{1}' not found in skeleton"),
					FText::FromString(Label), 
					FText::FromName(Ref.BoneName)).ToString(), 
					this);
			}
		};

		for (const FWvSpineWeight& Entry : Node.SpineBones)
		{
			Check(Entry.Bone, TEXT("SpineBone"));
		}

		Check(Node.GunBone, TEXT("GunBone"));
		Check(Node.HandPivotBone, TEXT("HandPivotBone"));
	}

	Super::ValidateAnimNodeDuringCompilation(ForSkeleton, MessageLog);
}

#undef LOCTEXT_NAMESPACE

