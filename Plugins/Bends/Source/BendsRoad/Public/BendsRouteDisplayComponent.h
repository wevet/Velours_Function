// Copyright 2022 wevet works All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "ProceduralMeshComponent.h"
#include "BendsRouteTypes.h"
#include "BendsRouteDisplayComponent.generated.h"

class UBendsRouteFollowerComponent;

/**
 * Draw the route of the UBendsRouteFollowerComponent for the same actor as a band on the road.
 * By default, it appears only in the scene capture (minimap). 
 * Only the portion ahead of the character's current position is drawn.
 */
UCLASS(ClassGroup = (Bends), meta = (BlueprintSpawnableComponent))
class BENDSROAD_API UBendsRouteDisplayComponent : public UProceduralMeshComponent
{
	GENERATED_BODY()

public:
	UBendsRouteDisplayComponent(const FObjectInitializer& ObjectInitializer);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	// 帯のマテリアル（Unlit、Two Sided、発光の色）
	UPROPERTY(EditAnywhere, Category = "Route Display")
	TObjectPtr<UMaterialInterface> RouteMaterial;

	UPROPERTY(EditAnywhere, Category = "Route Display")
	float Width = 300.f;

	// 道路から浮かせる高さ
	UPROPERTY(EditAnywhere, Category = "Route Display")
	float HeightOffset = 100.f;

	// 描く長さ（進んだところから先）
	UPROPERTY(EditAnywhere, Category = "Route Display")
	float MaxDrawDistance = 300000.f;

	// これだけ進んだら描き直す
	UPROPERTY(EditAnywhere, Category = "Route Display")
	float RebuildStep = 500.f;

	// シーンキャプチャ（ミニマップ）にだけ映す
	UPROPERTY(EditAnywhere, Category = "Route Display")
	bool bCaptureOnly = true;

private:
	void HandleRouteChanged(const FBendsRoute& Route);
	void Rebuild();

	TWeakObjectPtr<UBendsRouteFollowerComponent> Follower;
	FDelegateHandle RouteChangedHandle;
	float BuiltProgress = -1.f;
};