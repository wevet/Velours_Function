// Copyright 2022 wevet works All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "BoneControllers/AnimNode_SkeletalControlBase.h"
#include "AnimNode_WvWeaponBodyAdjust.generated.h"

UENUM()
enum class EWvRotationAxis : uint8
{
	Roll,
	Pitch,
	Yaw,
};

USTRUCT(BlueprintType)
struct QUADRUPEDIK_API FWvBoneRotateEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = Settings)
	FBoneReference Bone;

	/** 
	* Which axis to apply the input value to (corresponds to Rotation X/Y/Z of the Transform (Modify) Bone) 
	* 
	*/
	UPROPERTY(EditAnywhere, Category = Settings)
	EWvRotationAxis Axis = EWvRotationAxis::Pitch;

	/** 
	* Coefficient to multiply the input value by (e.g., Pitch / -15 → -0.0666667) 
	*/
	UPROPERTY(EditAnywhere, Category = Settings)
	float Scale = 1.f;

	FWvBoneRotateEntry() {}
	FWvBoneRotateEntry(FName InBone, EWvRotationAxis InAxis, float InScale)
		: Axis(InAxis), Scale(InScale)
	{
		Bone.BoneName = InBone;
	}
};

/**
 * Merge items 3 through 5 of Kinemation ABP_IK_Main
 *  3. Lean   : Add LeanAngle to the spine
 *  4. Curve  : Add VB ik_hand_gun to the IK_X/Y/Z/Roll/Pitch/Yaw curves
 *  5. Pitch  : Add Pitch to the spine with a coefficient
 */
USTRUCT(BlueprintInternalUseOnly)
struct QUADRUPEDIK_API FAnimNode_WvWeaponBodyAdjust : public FAnimNode_SkeletalControlBase
{
	GENERATED_BODY()

public:
	// ---- 3. Lean ----
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Lean, meta = (PinShownByDefault))
	float LeanAngle = 0.f;

	UPROPERTY(EditAnywhere, Category = Lean)
	TArray<FWvBoneRotateEntry> LeanBones;

	UPROPERTY(EditAnywhere, Category = Lean)
	TEnumAsByte<EBoneControlSpace> LeanRotationSpace = BCS_BoneSpace;

	// ---- 4. Curve ----
	UPROPERTY(EditAnywhere, Category = Curve)
	bool bEnableCurve = true;

	UPROPERTY(EditAnywhere, Category = Curve)
	FBoneReference CurveTargetBone;

	UPROPERTY(EditAnywhere, Category = Curve)
	FName CurveTranslationX = TEXT("IK_X");
	UPROPERTY(EditAnywhere, Category = Curve)
	FName CurveTranslationY = TEXT("IK_Y");
	UPROPERTY(EditAnywhere, Category = Curve)
	FName CurveTranslationZ = TEXT("IK_Z");
	UPROPERTY(EditAnywhere, Category = Curve)
	FName CurveRoll  = TEXT("IK_Roll");
	UPROPERTY(EditAnywhere, Category = Curve)
	FName CurvePitch = TEXT("IK_Pitch");
	UPROPERTY(EditAnywhere, Category = Curve)
	FName CurveYaw   = TEXT("IK_Yaw");

	UPROPERTY(EditAnywhere, Category = Curve)
	TEnumAsByte<EBoneControlSpace> CurveTranslationSpace = BCS_BoneSpace;

	UPROPERTY(EditAnywhere, Category = Curve)
	TEnumAsByte<EBoneControlSpace> CurveRotationSpace = BCS_BoneSpace;

	// ---- 5. Spine Pitch ----
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = SpinePitch, meta = (PinHiddenByDefault))
	bool bEnableSpinePitch = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = SpinePitch, meta = (PinShownByDefault))
	float Pitch = 0.f;

	UPROPERTY(EditAnywhere, Category = SpinePitch)
	TArray<FWvBoneRotateEntry> PitchBones;

	UPROPERTY(EditAnywhere, Category = SpinePitch)
	TEnumAsByte<EBoneControlSpace> PitchRotationSpace = BCS_BoneSpace;

public:
	FAnimNode_WvWeaponBodyAdjust();

	virtual void GatherDebugData(FNodeDebugData& DebugData) override;
	virtual void EvaluateSkeletalControl_AnyThread(FComponentSpacePoseContext& Output, TArray<FBoneTransform>& OutBoneTransforms) override;
	virtual bool IsValidToEvaluate(const USkeleton* Skeleton, const FBoneContainer& RequiredBones) override;

private:
	virtual void InitializeBoneReferences(const FBoneContainer& RequiredBones) override;

	static void ApplyAdditive(
		FComponentSpacePoseContext& Output,
		const FCompactPoseBoneIndex BoneIndex,
		const FVector& Translation, EBoneControlSpace TranslationSpace,
		const FRotator& Rotation, EBoneControlSpace RotationSpace);

	void ApplyRotateEntries(
		FComponentSpacePoseContext& Output,
		const TArray<FWvBoneRotateEntry>& Entries,
		float Value, EBoneControlSpace Space, float Weight) const;
};

