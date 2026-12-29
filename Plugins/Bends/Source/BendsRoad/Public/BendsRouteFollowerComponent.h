// Copyright 2022 wevet works All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "BendsRouteTypes.h"
#include "BendsRouteFollowerComponent.generated.h"

DECLARE_MULTICAST_DELEGATE_OneParam(FBendsRouteChanged, const FBendsRoute& /*Route*/);
DECLARE_MULTICAST_DELEGATE_TwoParams(FBendsRouteStateChanged, EBendsRouteState /*New*/, EBendsRouteState /*Old*/);

/**
 * Maintain a route to the destination and determine whether the owner (such as the player's car) is on that route. 
 * If they stray from it, search for the route again.
 * The destination can be a location or a moving actor (tracking).
 */
UCLASS(ClassGroup = (Bends), meta = (BlueprintSpawnableComponent))
class BENDSROAD_API UBendsRouteFollowerComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UBendsRouteFollowerComponent();

	void SetDestination(const FVector& Location);
	void SetTargetActor(AActor* Target);	// 動く目的地（追跡）
	void ClearDestination();

	bool HasDestination() const { return bHasDestination; }
	EBendsRouteState GetState() const { return State; }
	const FBendsRoute& GetRoute() const { return Route; }
	float GetProgress() const { return Progress; }
	float GetRemainingDistance() const { return Route.IsValid() ? FMath::Max(0.f, Route.Length - Progress) : 0.f; }

	FBendsRouteChanged& OnRouteChanged() { return RouteChanged; }
	FBendsRouteStateChanged& OnStateChanged() { return StateChanged; }

protected:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	// 走る車線のタグ（Project Settings > ZoneGraph の Tags）
	UPROPERTY(EditAnywhere, Category = "Route")
	FName LaneTag = TEXT("Vehicle");

	// 車線を探す半径
	UPROPERTY(EditAnywhere, Category = "Route")
	float SearchRadius = 1500.f;

	// 車線の幅の半分に足す、ルートの上とみなす横のずれ
	UPROPERTY(EditAnywhere, Category = "Route")
	float LateralTolerance = 300.f;

	// ルートの上で戻ってもよい距離
	UPROPERTY(EditAnywhere, Category = "Route")
	float BacktrackTolerance = 1000.f;

	// 外れかけてから、外れたとみなすまでの秒
	UPROPERTY(EditAnywhere, Category = "Route")
	float LeaveGraceTime = 1.f;

	// これより離れたら、猶予を待たずに外れたとみなす
	UPROPERTY(EditAnywhere, Category = "Route")
	float OffRouteDistance = 1500.f;

	// 探し直す間隔（最短）
	UPROPERTY(EditAnywhere, Category = "Route")
	float RerouteInterval = 1.f;

	// 動く目的地のとき、引き直す間隔と、引き直す動きの大きさ
	UPROPERTY(EditAnywhere, Category = "Route")
	float TargetReplanInterval = 2.f;

	UPROPERTY(EditAnywhere, Category = "Route")
	float TargetMoveTolerance = 1000.f;

	// 残りがこれより短ければ着いた
	UPROPERTY(EditAnywhere, Category = "Route")
	float ArriveDistance = 1000.f;

	UPROPERTY(EditAnywhere, Category = "Route")
	float LaneChangeCost = 2000.f;

	UPROPERTY(EditAnywhere, Category = "Route")
	float SampleStep = 300.f;

private:
	void Evaluate();
	bool Replan(const TCHAR* Reason);
	void SetState(EBendsRouteState NewState);

	FVector GetOwnerHeading() const;
	FVector GetGoalLocation() const;
	FBendsRouteQuery MakeQuery() const;

	FBendsRoute Route;
	EBendsRouteState State = EBendsRouteState::None;
	bool bHasDestination = false;
	FVector Destination = FVector::ZeroVector;
	TWeakObjectPtr<AActor> TargetActor;

	float Progress = 0.f;
	int32 SpanHint = INDEX_NONE;
	FVector PlannedGoal = FVector::ZeroVector;
	double LastReplanTime = -1000.0;
	double LeaveStartTime = -1.0;

	FBendsRouteChanged RouteChanged;
	FBendsRouteStateChanged StateChanged;
};

