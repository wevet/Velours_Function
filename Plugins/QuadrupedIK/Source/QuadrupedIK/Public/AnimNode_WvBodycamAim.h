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

public:
	FAnimNode_WvBodycamAim();

	virtual void GatherDebugData(FNodeDebugData& DebugData) override;
	virtual void EvaluateSkeletalControl_AnyThread(FComponentSpacePoseContext& Output, TArray<FBoneTransform>& OutBoneTransforms) override;
	virtual bool IsValidToEvaluate(const USkeleton* Skeleton, const FBoneContainer& RequiredBones) override;

private:
	virtual void InitializeBoneReferences(const FBoneContainer& RequiredBones) override;

	static void RotateAroundPivot(
		FComponentSpacePoseContext& Output, 
		FCompactPoseBoneIndex BoneIndex,
		const FQuat& DeltaCS, 
		const FVector& PivotCS);
};

