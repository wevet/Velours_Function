// Copyright 2022 wevet works All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "VTacticalMainAnimInstance.generated.h"

class AVBaseHuman;
/**
 * 
 */
UCLASS()
class VELOURS_API UVTacticalMainAnimInstance : public UAnimInstance
{
	GENERATED_BODY()
	
public:
	UVTacticalMainAnimInstance();
	virtual ~UVTacticalMainAnimInstance() {}

	virtual void NativeInitializeAnimation() override;
	virtual void NativeUninitializeAnimation() override;
	virtual void NativeBeginPlay() override;

	virtual void NativeUpdateAnimation(float DeltaSeconds) override;
	virtual void NativeThreadSafeUpdateAnimation(float DeltaSeconds) override;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "VTacticalAnimInstance")
	TObjectPtr<class AVBaseHuman> OwnedHuman{ nullptr };

};
