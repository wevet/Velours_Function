// Copyright 2022 wevet works All Rights Reserved.

#include "AnimNode_WvWeaponBodyAdjust.h"
#include "Animation/AnimInstanceProxy.h"
#include "AnimationRuntime.h"

FAnimNode_WvWeaponBodyAdjust::FAnimNode_WvWeaponBodyAdjust()
{
	// 3. Lean : Rotation Y (Pitch) = LeanAngle
	LeanBones =
	{
		FWvBoneRotateEntry(TEXT("spine_01"), EWvRotationAxis::Pitch, 1.f),
		FWvBoneRotateEntry(TEXT("spine_02"), EWvRotationAxis::Pitch, 1.f),
		FWvBoneRotateEntry(TEXT("spine_03"), EWvRotationAxis::Pitch, 1.f),
		FWvBoneRotateEntry(TEXT("spine_04"), EWvRotationAxis::Pitch, 1.f),
		FWvBoneRotateEntry(TEXT("spine_05"), EWvRotationAxis::Pitch, 1.f),
	};

	// 4. Curve
	CurveTargetBone.BoneName = TEXT("VB ik_hand_gun");

	// 5. Spine Pitch : Rotation X (Roll) = Pitch / -15 (01-03), Pitch / -2.5 (04-05)
	PitchBones =
	{
		FWvBoneRotateEntry(TEXT("spine_01"), EWvRotationAxis::Roll, 1.f / -15.f),
		FWvBoneRotateEntry(TEXT("spine_02"), EWvRotationAxis::Roll, 1.f / -15.f),
		FWvBoneRotateEntry(TEXT("spine_03"), EWvRotationAxis::Roll, 1.f / -15.f),
		FWvBoneRotateEntry(TEXT("spine_04"), EWvRotationAxis::Roll, 1.f / -2.5f),
		FWvBoneRotateEntry(TEXT("spine_05"), EWvRotationAxis::Roll, 1.f / -2.5f),
	};
}

void FAnimNode_WvWeaponBodyAdjust::GatherDebugData(FNodeDebugData& DebugData)
{
	DECLARE_SCOPE_HIERARCHICAL_COUNTER_ANIMNODE(GatherDebugData)
	FString DebugLine = DebugData.GetNodeName(this);
	DebugLine += FString::Printf(TEXT("(Lean: %.2f, Pitch: %.2f)"), LeanAngle, Pitch);
	DebugData.AddDebugItem(DebugLine);
	ComponentPose.GatherDebugData(DebugData);
}

void FAnimNode_WvWeaponBodyAdjust::ApplyAdditive(
	FComponentSpacePoseContext& Output,
	const FCompactPoseBoneIndex BoneIndex,
	const FVector& Translation, EBoneControlSpace TranslationSpace,
	const FRotator& Rotation, EBoneControlSpace RotationSpace)
{
	const FTransform ComponentTransform = Output.AnimInstanceProxy->GetComponentTransform();
	FTransform NewBoneTM = Output.Pose.GetComponentSpaceTransform(BoneIndex);

	// FAnimNode_ModifyBone の Add to Existing と同じ計算
	if (!Rotation.IsNearlyZero())
	{
		FAnimationRuntime::ConvertCSTransformToBoneSpace(ComponentTransform, Output.Pose, NewBoneTM, BoneIndex, RotationSpace);
		NewBoneTM.SetRotation(FQuat(Rotation) * NewBoneTM.GetRotation());
		FAnimationRuntime::ConvertBoneSpaceTransformToCS(ComponentTransform, Output.Pose, NewBoneTM, BoneIndex, RotationSpace);
	}

	if (!Translation.IsNearlyZero())
	{
		FAnimationRuntime::ConvertCSTransformToBoneSpace(ComponentTransform, Output.Pose, NewBoneTM, BoneIndex, TranslationSpace);
		NewBoneTM.AddToTranslation(Translation);
		FAnimationRuntime::ConvertBoneSpaceTransformToCS(ComponentTransform, Output.Pose, NewBoneTM, BoneIndex, TranslationSpace);
	}

	// 1本ずつ書き込む → 子（首・VB・手のターゲット）が追従し、次の計算に反映される
	TArray<FBoneTransform> Single;
	Single.Add(FBoneTransform(BoneIndex, NewBoneTM));
	Output.Pose.SafeSetCSBoneTransforms(Single);
}

void FAnimNode_WvWeaponBodyAdjust::ApplyRotateEntries(
	FComponentSpacePoseContext& Output,
	const TArray<FWvBoneRotateEntry>& Entries,
	float Value, EBoneControlSpace Space, float Weight) const
{
	if (FMath::IsNearlyZero(Value))
	{
		return;
	}

	const FBoneContainer& BoneContainer = Output.Pose.GetPose().GetBoneContainer();
	for (const FWvBoneRotateEntry& Entry : Entries)
	{
		if (!Entry.Bone.IsValidToEvaluate(BoneContainer))
		{
			continue;
		}

		const float Angle = Value * Entry.Scale * Weight;
		FRotator Rot = FRotator::ZeroRotator;
		switch (Entry.Axis)
		{
		case EWvRotationAxis::Roll:
			Rot.Roll = Angle;
			break;
		case EWvRotationAxis::Pitch:
			Rot.Pitch = Angle;
			break;
		case EWvRotationAxis::Yaw:
			Rot.Yaw = Angle;
			break;
		}

		ApplyAdditive(
			Output,
			Entry.Bone.GetCompactPoseIndex(BoneContainer),
			FVector::ZeroVector,
			Space,
			Rot,
			Space);
	}
}

void FAnimNode_WvWeaponBodyAdjust::EvaluateSkeletalControl_AnyThread(FComponentSpacePoseContext& Output, TArray<FBoneTransform>& OutBoneTransforms)
{
	DECLARE_SCOPE_HIERARCHICAL_COUNTER_ANIMNODE(EvaluateSkeletalControl_AnyThread)

	// 段階的にポーズへ直接書き込むので、Alpha はここで値に掛ける（OutBoneTransforms は空のまま）
	const float Weight = ActualAlpha;

	// 3. Lean
	ApplyRotateEntries(Output, LeanBones, LeanAngle, LeanRotationSpace, Weight);

	// 4. Curve-based animation
	if (bEnableCurve)
	{
		const FBoneContainer& BoneContainer = Output.Pose.GetPose().GetBoneContainer();
		if (CurveTargetBone.IsValidToEvaluate(BoneContainer))
		{
			const FVector Translation(
				Output.Curve.Get(CurveTranslationX),
				Output.Curve.Get(CurveTranslationY),
				Output.Curve.Get(CurveTranslationZ));

			// FRotator(Pitch, Yaw, Roll)
			const FRotator Rotation(
				Output.Curve.Get(CurvePitch),
				Output.Curve.Get(CurveYaw),
				Output.Curve.Get(CurveRoll));

			ApplyAdditive(Output,
				CurveTargetBone.GetCompactPoseIndex(BoneContainer),
				Translation * Weight,
				CurveTranslationSpace,
				Rotation * Weight,
				CurveRotationSpace);
		}
	}

	// 5. Spine pitch
	if (bEnableSpinePitch)
	{
		ApplyRotateEntries(Output, PitchBones, Pitch, PitchRotationSpace, Weight);
	}

}

bool FAnimNode_WvWeaponBodyAdjust::IsValidToEvaluate(const USkeleton* Skeleton, const FBoneContainer& RequiredBones)
{
	return true; // 各ステップ内で個別にチェック
}

void FAnimNode_WvWeaponBodyAdjust::InitializeBoneReferences(const FBoneContainer& RequiredBones)
{
	DECLARE_SCOPE_HIERARCHICAL_COUNTER_ANIMNODE(InitializeBoneReferences)

	for (FWvBoneRotateEntry& Entry : LeanBones)
	{
		Entry.Bone.Initialize(RequiredBones);
	}

	CurveTargetBone.Initialize(RequiredBones);

	for (FWvBoneRotateEntry& Entry : PitchBones)
	{
		Entry.Bone.Initialize(RequiredBones);
	}
}

