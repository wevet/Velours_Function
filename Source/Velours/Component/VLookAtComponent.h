// Copyright 2022 wevet works All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Look/BendsLookAtComponent.h"
#include "VLookAtComponent.generated.h"

class ABasePawn;

/**
 * Velours の見る側。ABasePawn に付く。
 * プレイヤー：BendsCore の既定（ControlRotation）。NPC：LocomotionComponent の SetDirectedLook（AimOffset で頭・上半身）。
 */
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class VELOURS_API UVLookAtComponent : public UBendsLookAtComponent
{
	GENERATED_BODY()

protected:
	virtual void BeginPlay() override;
	virtual FVector GetEyeLocation() const override;
	virtual FRotator GetHeadRotation() const override;
	virtual bool ApplyHead(const FVector& TargetPoint, const FBendsLookHeadSettings& Settings, float DeltaTime) override;
	virtual void ClearHead() override;

private:
	TWeakObjectPtr<ABasePawn> Pawn;
};
