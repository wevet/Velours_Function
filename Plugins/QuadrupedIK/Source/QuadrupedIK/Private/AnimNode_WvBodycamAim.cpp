// Copyright 2022 wevet works All Rights Reserved.

#include "AnimNode_WvBodycamAim.h"
#include "AnimationRuntime.h"
#include "Animation/AnimInstanceProxy.h"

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

	const FRotator Spine = bEnableSmoothing ? SmoothedSpine : SpineOffset;
	const FRotator Hand = bEnableSmoothing ? SmoothedHand : HandOffset;

	// 1. 背骨：見る向き（全体）＋ 手の遊び（上部だけ）
	double CumulativeYaw = 0.0;

	for (const FWvSpineWeight& Entry : SpineBones)
	{
		if (!Entry.Bone.IsValidToEvaluate(BoneContainer))
		{
			continue;
		}

		const float Yaw = (Spine.Yaw * Entry.ViewWeight + Hand.Yaw * Entry.AimWeight) * W;
		const float Pitch = (Spine.Pitch * Entry.ViewWeight + Hand.Pitch * Entry.AimWeight) * W;
		CumulativeYaw += Yaw;
		if (FMath::IsNearlyZero(Yaw) && FMath::IsNearlyZero(Pitch))
		{
			continue;
		}

		const FQuat YawQ(Up, FMath::DegreesToRadians(Yaw));
		// ピッチの軸は「ここまでに回ったヨーの合計」での右方向
		const FVector PitchAxis = FQuat(Up, FMath::DegreesToRadians(CumulativeYaw)).RotateVector(Right);
		const FQuat PitchQ(PitchAxis, FMath::DegreesToRadians(-Pitch * PitchSign));

		const FCompactPoseBoneIndex Idx = Entry.Bone.GetCompactPoseIndex(BoneContainer);
		RotateAroundPivot(Output, Idx, PitchQ * YawQ, Output.Pose.GetComponentSpaceTransform(Idx).GetLocation());
	}

	// 2. 予備：銃だけを目の位置を中心に回す
	if (bRotateGunByHand && GunBone.IsValidToEvaluate(BoneContainer) && HandPivotBone.IsValidToEvaluate(BoneContainer))
	{
		const FQuat ViewYawQ(Up, Rad(Spine.Yaw * W));
		const FQuat ViewPitchQ(ViewYawQ.RotateVector(Right), Rad(-Spine.Pitch * PitchSign * W));
		const FQuat ViewQ = ViewPitchQ * ViewYawQ;
		const FVector ViewUp = ViewQ.RotateVector(Up);
		const FVector ViewRight = ViewQ.RotateVector(Right);

		const FCompactPoseBoneIndex PivotIdx = HandPivotBone.GetCompactPoseIndex(BoneContainer);
		const FVector EyeCS = Output.Pose.GetComponentSpaceTransform(PivotIdx).GetLocation()
			+ ViewQ.RotateVector(HandPivotOffsetCS);

		const FQuat HandYawQ(ViewUp, Rad(Hand.Yaw * W));
		const FQuat HandPitchQ(HandYawQ.RotateVector(ViewRight), Rad(-Hand.Pitch * PitchSign * W));

		RotateAroundPivot(Output, GunBone.GetCompactPoseIndex(BoneContainer), HandPitchQ * HandYawQ, EyeCS);
	}

	// 回転は計算のたびにポーズへ直接書き込む（RotateAroundPivotの中のSafeSetCSBoneTransforms）
	// OutBoneTransformsは空のまま返す → 基底クラスのブレンドは実行されない
	// その代わりに、Alpha（ActualAlpha）は各角度に掛けて反映する
	OutBoneTransforms.Reset();

}

void FAnimNode_WvBodycamAim::Initialize_AnyThread(const FAnimationInitializeContext& Context)
{
	Super::Initialize_AnyThread(Context);
	bSmoothInitialized = false;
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

void FAnimNode_WvBodycamAim::CriticalSpring(double& Value, double& Velocity, double Target, double SmoothTime, double DeltaTime)
{
	// UVFirstPersonMotionComponent と同じ近似
	const double Omega = 2.0 / SmoothTime;
	const double X = Omega * DeltaTime;
	const double Exp = 1.0 / (1.0 + X + 0.48 * X * X + 0.235 * X * X * X);
	const double Change = Value - Target;
	const double Temp = (Velocity + Omega * Change) * DeltaTime;
	Velocity = (Velocity - Omega * Temp) * Exp;
	Value = Target + (Change + Temp) * Exp;
}

void FAnimNode_WvBodycamAim::SmoothRotator(FRotator& Value, FVector2D& Velocity, const FRotator& Target,
	float SmoothTime, float DeltaTime, float InSnapThreshold)
{
	const double DiffYaw = FRotator::NormalizeAxis(Target.Yaw - Value.Yaw);
	const double DiffPitch = FRotator::NormalizeAxis(Target.Pitch - Value.Pitch);

	if (SmoothTime <= KINDA_SMALL_NUMBER || FMath::Abs(DiffYaw) > InSnapThreshold || FMath::Abs(DiffPitch) > InSnapThreshold)
	{
		Value = Target;
		Velocity = FVector2D::ZeroVector;
		return;
	}

	// 角度の折り返しを避けるため、目標を現在値の近くに寄せてから追従
	CriticalSpring(Value.Yaw, Velocity.X, Value.Yaw + DiffYaw, SmoothTime, DeltaTime);
	CriticalSpring(Value.Pitch, Velocity.Y, Value.Pitch + DiffPitch, SmoothTime, DeltaTime);
	Value.Roll = 0.f;
}

void FAnimNode_WvBodycamAim::UpdateInternal(const FAnimationUpdateContext& Context)
{
	// ピンの値（SpineOffset / HandOffset）はここまでに更新済み
	Super::UpdateInternal(Context);

	// 前のフレームで更新されていなければ（Alpha が 0 だった、ノードが非アクティブだった）、追従をリセット
	if (!UpdateCounter.WasSynchronizedCounter(Context.AnimInstanceProxy->GetUpdateCounter()))
	{
		bSmoothInitialized = false;
	}
	UpdateCounter.SynchronizeWith(Context.AnimInstanceProxy->GetUpdateCounter());

	const float DeltaTime = Context.GetDeltaTime();

	if (!bEnableSmoothing || !bSmoothInitialized)
	{
		SmoothedSpine = SpineOffset;
		SmoothedHand = HandOffset;
		SpineVelocity = HandVelocity = FVector2D::ZeroVector;
		bSmoothInitialized = true;
		return;
	}

	SmoothRotator(SmoothedSpine, SpineVelocity, SpineOffset, SpineSmoothTime, DeltaTime, SnapThreshold);
	SmoothRotator(SmoothedHand, HandVelocity, HandOffset, HandSmoothTime, DeltaTime, SnapThreshold);
}

