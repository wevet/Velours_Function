// Copyright 2022 wevet works All Rights Reserved.


#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "BendsViewMode.generated.h"

UENUM(BlueprintType)
enum class EBendsViewMode : uint8
{
	FirstPerson,
	ThirdPerson,
};

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UBendsViewModeProvider : public UInterface
{
	GENERATED_BODY()
};

/**
 * An interface that returns the current viewpoint (FPS or TPS). Implemented by the player’s pawn.
 * Used by mechanisms that change behavior based on the viewpoint, such as how to find interactive elements, subtitle positioning, and camera effects.
 * While Part 1 is FPS-only, in preparation for Part 2’s TPS mode, any entity that needs to know the viewpoint must go through this interface.
 */
class BENDSCORE_API IBendsViewModeProvider
{
	GENERATED_BODY()

public:
	virtual EBendsViewMode GetViewMode() const { return EBendsViewMode::FirstPerson; }

	// アクターが実装していなければFPSとして扱う
	static EBendsViewMode GetViewModeOf(const AActor* Actor);
};



