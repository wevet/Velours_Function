// Copyright 2022 wevet works All Rights Reserved.

#include "RigUnit_WvGripAlign.h"
#include "Units/RigUnitContext.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(RigUnit_WvGripAlign)

FRigUnit_WvGripAlign_Execute()
{
	DECLARE_SCOPE_HIERARCHICAL_COUNTER_RIGUNIT()

	URigHierarchy* Hierarchy = ExecuteContext.Hierarchy;
	if (!Hierarchy)
	{
		return;
	}

	if (!CachedAnchor.UpdateCache(AnchorItem, Hierarchy))
	{
		UE_CONTROLRIG_RIGUNIT_REPORT_WARNING(TEXT("Anchor '%s' is not valid."), *AnchorItem.ToString());
		return;
	}

	if (!CachedIKHand.UpdateCache(IKHandItem, Hierarchy))
	{
		UE_CONTROLRIG_RIGUNIT_REPORT_WARNING(TEXT("IKHand '%s' is not valid."), *IKHandItem.ToString());
		return;
	}

	if (!CachedGun.UpdateCache(GunItem, Hierarchy))
	{
		UE_CONTROLRIG_RIGUNIT_REPORT_WARNING(TEXT("Gun '%s' is not valid."), *GunItem.ToString());
		return;
	}

	const FTransform AnchorGlobal = Hierarchy->GetGlobalTransform(CachedAnchor);
	const FTransform IKHandGlobal = Hierarchy->GetGlobalTransform(CachedIKHand);
	const FTransform GunGlobal = Hierarchy->GetGlobalTransform(CachedGun);

	// ik_hand_r から見た銃 = 元データの握り
	GripOffset = GunGlobal.GetRelativeTransform(IKHandGlobal);

	// 実際の手に握りを当てはめる
	FTransform Target = GripOffset * HandSpaceAdjust.Inverse() * AnchorGlobal;
	Target.SetScale3D(GunGlobal.GetScale3D());

	const float ClampedWeight = FMath::Clamp(Weight, 0.f, 1.f);
	if (ClampedWeight < 1.f - KINDA_SMALL_NUMBER)
	{
		FTransform Blended;
		Blended.Blend(GunGlobal, Target, ClampedWeight);
		Target = Blended;
	}

	AlignedTransform = Target;

	if (ClampedWeight > KINDA_SMALL_NUMBER)
	{
		Hierarchy->SetGlobalTransformByIndex(
			CachedGun.GetIndex(),
			Target,
			/*bInitial*/ false,
			/*bAffectChildren*/ bPropagateToChildren,
			/*bSetupUndo*/ false,
			/*bPrintPythonCommand*/ false);
	}
}

