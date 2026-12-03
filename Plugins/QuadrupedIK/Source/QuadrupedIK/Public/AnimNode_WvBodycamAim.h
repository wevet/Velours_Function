// Copyright 2022 wevet works All Rights Reserved.
#pragma once


#include "CoreMinimal.h"
#include "BoneControllers/AnimNode_SkeletalControlBase.h"
#include "AnimNode_WvBodycamAim.generated.h"


USTRUCT(BlueprintType)
struct QUADRUPEDIK_API FWvSpineWeight
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = Settings)
	FBoneReference Bone;

	/** 見る向き（SpineOffset）の配分。合計 1.0 */
	UPROPERTY(EditAnywhere, Category = Settings)
	float ViewWeight = 0.f;

	/** 手の遊び（HandOffset）の配分。上部の背骨だけに入れる。合計 1.0 */
	UPROPERTY(EditAnywhere, Category = Settings)
	float AimWeight = 0.f;

	FWvSpineWeight() {}
	FWvSpineWeight(FName InBone, float InView, float InAim)
		: ViewWeight(InView), AimWeight(InAim)
	{
		Bone.BoneName = InBone;
	}
};

USTRUCT(BlueprintInternalUseOnly)
struct QUADRUPEDIK_API FAnimNode_WvBodycamAim : public FAnimNode_SkeletalControlBase
{
	GENERATED_BODY()

public:
	/** アクターに対する上部の背骨の向き（Component から渡す） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Input, meta = (PinShownByDefault))
	FRotator SpineOffset = FRotator::ZeroRotator;

	/** 背骨に対する銃（手）の向き */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Input, meta = (PinShownByDefault))
	FRotator HandOffset = FRotator::ZeroRotator;

	UPROPERTY(EditAnywhere, Category = Spine)
	TArray<FWvSpineWeight> SpineBones;

	UPROPERTY(EditAnywhere, Category = Axis)
	FVector ForwardAxisCS = FVector(0.f, 1.f, 0.f);

	UPROPERTY(EditAnywhere, Category = Axis)
	FVector UpAxisCS = FVector(0.f, 0.f, 1.f);

	UPROPERTY(EditAnywhere, Category = Axis)
	float PitchSign = 1.f;

	UPROPERTY(EditAnywhere, Category = Axis)
	FVector RightAxisCS = FVector(1.f, 0.f, 0.f);

	UPROPERTY(EditAnywhere, Category = Hand)
	bool bRotateGunByHand = false;

	UPROPERTY(EditAnywhere, Category = Hand, meta = (EditCondition = "bRotateGunByHand"))
	FBoneReference GunBone;

	UPROPERTY(EditAnywhere, Category = Hand, meta = (EditCondition = "bRotateGunByHand"))
	FBoneReference HandPivotBone;

	UPROPERTY(EditAnywhere, Category = Hand, meta = (EditCondition = "bRotateGunByHand"))
	FVector HandPivotOffsetCS = FVector(0.f, 10.f, 8.f);

	UPROPERTY(EditAnywhere, Category = Smoothing)
	bool bEnableSmoothing = true;

	/** 見る向きの追従時間（秒）。体の重さ */
	UPROPERTY(EditAnywhere, Category = Smoothing, meta = (ClampMin = "0.0", EditCondition = "bEnableSmoothing", PinHiddenByDefault))
	float SpineSmoothTime = 0.06f;

	/** 手の遊びの追従時間（秒）。腕の重さ */
	UPROPERTY(EditAnywhere, Category = Smoothing, meta = (ClampMin = "0.0", EditCondition = "bEnableSmoothing", PinHiddenByDefault))
	float HandSmoothTime = 0.08f;

	/** 差がこれ以上なら追従せずに即座に合わせる（テレポート、視点の切り替え） */
	UPROPERTY(EditAnywhere, Category = Smoothing, meta = (EditCondition = "bEnableSmoothing", PinHiddenByDefault))
	float SnapThreshold = 45.f;

public:
	FAnimNode_WvBodycamAim();

	virtual void GatherDebugData(FNodeDebugData& DebugData) override;
	virtual void EvaluateSkeletalControl_AnyThread(FComponentSpacePoseContext& Output, TArray<FBoneTransform>& OutBoneTransforms) override;
	virtual bool IsValidToEvaluate(const USkeleton* Skeleton, const FBoneContainer& RequiredBones) override;

	virtual void UpdateInternal(const FAnimationUpdateContext& Context) override;
	virtual void Initialize_AnyThread(const FAnimationInitializeContext& Context) override;

private:
	virtual void InitializeBoneReferences(const FBoneContainer& RequiredBones) override;

	static void RotateAroundPivot(
		FComponentSpacePoseContext& Output, 
		FCompactPoseBoneIndex BoneIndex,
		const FQuat& DeltaCS, 
		const FVector& PivotCS);

	static void CriticalSpring(double& Value, double& Velocity, double Target, double SmoothTime, double DeltaTime);
	static void SmoothRotator(FRotator& Value, FVector2D& Velocity, const FRotator& Target, float SmoothTime, float DeltaTime, float SnapThreshold);

	FRotator SmoothedSpine = FRotator::ZeroRotator;
	FRotator SmoothedHand = FRotator::ZeroRotator;
	FVector2D SpineVelocity = FVector2D::ZeroVector;   // (Yaw, Pitch)
	FVector2D HandVelocity = FVector2D::ZeroVector;
	bool bSmoothInitialized = false;

	FGraphTraversalCounter UpdateCounter;
};

