// Copyright 2022 wevet works All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "BendsLookAtPointComponent.generated.h"

/**
 * 見る点の目印（当たり判定なし）。見せたい小物に付けて、見せたい位置に置く。
 * PointName を入れると、名前でも探せる（マスターから呼ぶとき用）。
 */
UCLASS(ClassGroup = (Bends), meta = (BlueprintSpawnableComponent))
class BENDSCORE_API UBendsLookAtPointComponent : public USceneComponent
{
	GENERATED_BODY()

public:
	UBendsLookAtPointComponent();

	FName GetPointName() const { return PointName; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	// 世界の中で重ならない名前にする。空なら名前では探せない
	UPROPERTY(EditAnywhere, Category = "Bends")
	FName PointName;
};

