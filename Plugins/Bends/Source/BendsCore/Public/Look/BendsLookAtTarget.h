// Copyright 2022 wevet works All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "BendsLookAtTarget.generated.h"

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UBendsLookAtTarget : public UInterface
{
	GENERATED_BODY()
};

/**
 * 見られるときの点を答える（C++ のみ）。キャラは頭や目のソケットを返す。
 * 実装がないアクターは、UBendsLookAtPointComponent → ポーンの目の位置 → ActorLocation の順で決める。
 */
class BENDSCORE_API IBendsLookAtTarget
{
	GENERATED_BODY()

public:
	// ワールドの点。false を返すと、次の方法で決める
	virtual bool GetLookAtPoint(FVector& OutPoint) const { return false; }
};

