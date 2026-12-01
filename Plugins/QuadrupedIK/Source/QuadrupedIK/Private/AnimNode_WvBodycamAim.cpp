// Copyright 2022 wevet works All Rights Reserved.

#include "AnimNode_WvBodycamAim.h"
#include "AnimationRuntime.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(AnimNode_WvBodycamAim)

FAnimNode_WvBodycamAim::FAnimNode_WvBodycamAim()
{
	SpineBones =
	{
		FWvSpineWeight(TEXT("spine_01"), 0.10f, 0.0f),
		FWvSpineWeight(TEXT("spine_02"), 0.15f, 0.0f),
		FWvSpineWeight(TEXT("spine_03"), 0.25f, 0.0f),
		FWvSpineWeight(TEXT("spine_04"), 0.25f, 0.4f),
		FWvSpineWeight(TEXT("spine_05"), 0.25f, 0.6f),
	};
	
	GunBone.BoneName = TEXT("VB ik_hand_gun");
	HandPivotBone.BoneName = TEXT("spine_05");
}

void FAnimNode_WvBodycamAim::GatherDebugData(FNodeDebugData& DebugData)
{
	FString DebugLine = DebugData.GetNodeName(this);
	DebugLine += FString::Printf(TEXT("(Spine Y%.1f P%.1f / Hand Y%.1f P%.1f)"),
		SpineOffset.Yaw, SpineOffset.Pitch, HandOffset.Yaw, HandOffset.Pitch);
	DebugData.AddDebugItem(DebugLine);
	ComponentPose.GatherDebugData(DebugData);
}

void FAnimNode_WvBodycamAim::RotateAroundPivot(FComponentSpacePoseContext& Output, FCompactPoseBoneIndex BoneIndex,
	const FQuat& DeltaCS, const FVector& PivotCS)
{
	FTransform BoneCS = Output.Pose.GetComponentSpaceTransform(BoneIndex);
	BoneCS.SetLocation(PivotCS + DeltaCS.RotateVector(BoneCS.GetLocation() - PivotCS));
	BoneCS.SetRotation(DeltaCS * BoneCS.GetRotation());

	TArray<FBoneTransform> Single;
	Single.Add(FBoneTransform(BoneIndex, BoneCS));
	Output.Pose.SafeSetCSBoneTransforms(Single); // 子は追従する
}


void FAnimNode_WvBodycamAim::EvaluateSkeletalControl_AnyThread(FComponentSpacePoseContext& Output, TArray<FBoneTransform>& OutBoneTransforms)
{
	const FBoneContainer& BoneContainer = Output.Pose.GetPose().GetBoneContainer();
	const float W = ActualAlpha;

	const FVector Up = UpAxisCS.GetSafeNormal();
	const FVector Forward = ForwardAxisCS.GetSafeNormal();
	const FVector Right = FVector::CrossProduct(Up, Forward).GetSafeNormal();

	auto Rad = [](float Deg) { return FMath::DegreesToRadians(Deg); };

	// 1. 背骨：見る向き（全体）＋ 手の遊び（上部だけ）
	for (const FWvSpineWeight& Entry : SpineBones)
	{
		if (!Entry.Bone.IsValidToEvaluate(BoneContainer))
		{
			continue;
		}

		const float Yaw = (SpineOffset.Yaw * Entry.ViewWeight + HandOffset.Yaw * Entry.AimWeight) * W;
		const float Pitch = (SpineOffset.Pitch * Entry.ViewWeight + HandOffset.Pitch * Entry.AimWeight) * W;
		if (FMath::IsNearlyZero(Yaw) && FMath::IsNearlyZero(Pitch))
		{
			continue;
		}

		const FQuat YawQ(Up, Rad(Yaw));
		const FQuat PitchQ(YawQ.RotateVector(Right), Rad(-Pitch * PitchSign));

		const FCompactPoseBoneIndex Idx = Entry.Bone.GetCompactPoseIndex(BoneContainer);
		RotateAroundPivot(Output, Idx, PitchQ * YawQ, Output.Pose.GetComponentSpaceTransform(Idx).GetLocation());
	}

	// 2. 予備：銃だけを目の位置を中心に回す
	if (bRotateGunByHand && GunBone.IsValidToEvaluate(BoneContainer) && HandPivotBone.IsValidToEvaluate(BoneContainer))
	{
		const FQuat ViewYawQ(Up, Rad(SpineOffset.Yaw * W));
		const FQuat ViewPitchQ(ViewYawQ.RotateVector(Right), Rad(-SpineOffset.Pitch * PitchSign * W));
		const FQuat ViewQ = ViewPitchQ * ViewYawQ;
		const FVector ViewUp = ViewQ.RotateVector(Up);
		const FVector ViewRight = ViewQ.RotateVector(Right);

		const FCompactPoseBoneIndex PivotIdx = HandPivotBone.GetCompactPoseIndex(BoneContainer);
		const FVector EyeCS = Output.Pose.GetComponentSpaceTransform(PivotIdx).GetLocation()
			+ ViewQ.RotateVector(HandPivotOffsetCS);

		const FQuat HandYawQ(ViewUp, Rad(HandOffset.Yaw * W));
		const FQuat HandPitchQ(HandYawQ.RotateVector(ViewRight), Rad(-HandOffset.Pitch * PitchSign * W));

		RotateAroundPivot(Output, GunBone.GetCompactPoseIndex(BoneContainer), HandPitchQ * HandYawQ, EyeCS);
	}

	// 回転は計算のたびにポーズへ直接書き込む（RotateAroundPivotの中のSafeSetCSBoneTransforms）
	// OutBoneTransformsは空のまま返す → 基底クラスのブレンドは実行されない
	// その代わりに、Alpha（ActualAlpha）は各角度に掛けて反映する
	OutBoneTransforms.Reset();

}

bool FAnimNode_WvBodycamAim::IsValidToEvaluate(const USkeleton* Skeleton, const FBoneContainer& RequiredBones)
{
	return true;
}

void FAnimNode_WvBodycamAim::InitializeBoneReferences(const FBoneContainer& RequiredBones)
{
	for (FWvSpineWeight& Entry : SpineBones)
	{
		Entry.Bone.Initialize(RequiredBones);
	}

	GunBone.Initialize(RequiredBones);
	HandPivotBone.Initialize(RequiredBones);
}

