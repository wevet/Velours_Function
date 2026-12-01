// Copyright 2022 wevet works All Rights Reserved.


#include "Animation/VTacticalMainAnimInstance.h"
#include "Character/VMetaHumanVisualActor.h"
#include "Character/VBaseHuman.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(VTacticalMainAnimInstance)


UVTacticalMainAnimInstance::UVTacticalMainAnimInstance()
{
}

void UVTacticalMainAnimInstance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();
}

void UVTacticalMainAnimInstance::NativeUninitializeAnimation()
{
	Super::NativeUninitializeAnimation();
}

void UVTacticalMainAnimInstance::NativeBeginPlay()
{
	Super::NativeBeginPlay();
}

void UVTacticalMainAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);

	if (!OwnedHuman)
	{
		if (AVMetaHumanVisualActor* RawOwner = Cast<AVMetaHumanVisualActor>(GetOwningActor()))
		{
			OwnedHuman = Cast<AVBaseHuman>(RawOwner->GetOwner());
		}
	}

}

void UVTacticalMainAnimInstance::NativeThreadSafeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeThreadSafeUpdateAnimation(DeltaSeconds);
}

