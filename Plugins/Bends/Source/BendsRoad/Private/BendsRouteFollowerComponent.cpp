// Copyright 2022 wevet works All Rights Reserved.

#include "BendsRouteFollowerComponent.h"
#include "BendsRoad.h"
#include "BendsRoadSubsystem.h"
#include "GameFramework/Actor.h"
#include "Engine/World.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(BendsRouteFollowerComponent)

UBendsRouteFollowerComponent::UBendsRouteFollowerComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;	// 目的地を決めたら動く
	PrimaryComponentTick.TickInterval = 0.1f;
	PrimaryComponentTick.TickGroup = TG_PostPhysics;
}

void UBendsRouteFollowerComponent::SetDestination(const FVector& Location)
{
	bHasDestination = true;
	Destination = Location;
	TargetActor.Reset();
	SetComponentTickEnabled(true);
	Replan(TEXT("new destination"));
}

void UBendsRouteFollowerComponent::SetTargetActor(AActor* Target)
{
	if (!Target)
	{
		ClearDestination();
		return;
	}

	bHasDestination = true;
	TargetActor = Target;
	SetComponentTickEnabled(true);
	Replan(TEXT("new target"));
}

void UBendsRouteFollowerComponent::ClearDestination()
{
	bHasDestination = false;
	TargetActor.Reset();
	Route.Reset();
	Progress = 0.f;
	SpanHint = INDEX_NONE;
	LeaveStartTime = -1.0;
	SetComponentTickEnabled(false);

	RouteChanged.Broadcast(Route);
	SetState(EBendsRouteState::None);
}

void UBendsRouteFollowerComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	Evaluate();
}

FBendsRouteQuery UBendsRouteFollowerComponent::MakeQuery() const
{
	FBendsRouteQuery Query;
	if (const UBendsRoadSubsystem* Road = UBendsRoadSubsystem::Get(this))
	{
		Query.TagFilter = Road->MakeTagFilter(LaneTag);
	}
	Query.SearchRadius = SearchRadius;
	Query.LaneChangeCost = LaneChangeCost;
	Query.SampleStep = SampleStep;
	return Query;
}

FVector UBendsRouteFollowerComponent::GetOwnerHeading() const
{
	const AActor* Owner = GetOwner();
	if (!Owner)
	{
		return FVector::ZeroVector;
	}

	// 走っていれば進む向き、止まっていれば車の前
	const FVector Velocity = Owner->GetVelocity();
	return Velocity.SizeSquared2D() > FMath::Square(100.f) ? Velocity.GetSafeNormal2D() : Owner->GetActorForwardVector();
}

FVector UBendsRouteFollowerComponent::GetGoalLocation() const
{
	return TargetActor.IsValid() ? TargetActor->GetActorLocation() : Destination;
}

bool UBendsRouteFollowerComponent::Replan(const TCHAR* Reason)
{
	LastReplanTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;

	const UBendsRoadSubsystem* Road = UBendsRoadSubsystem::Get(this);
	const AActor* Owner = GetOwner();
	if (!Road || !Owner || !bHasDestination)
	{
		return false;
	}

	const FBendsRouteQuery Query = MakeQuery();
	const FVector Goal = GetGoalLocation();

	FZoneGraphLaneLocation Start;
	FZoneGraphLaneLocation End;
	float Ignored = 0.f;

	// 目的地の車線の向き：動く目的地なら、その進む向き
	FVector GoalHeading = FVector::ZeroVector;
	if (TargetActor.IsValid())
	{
		const FVector Velocity = TargetActor->GetVelocity();
		GoalHeading = Velocity.SizeSquared2D() > FMath::Square(100.f) ? Velocity.GetSafeNormal2D() : TargetActor->GetActorForwardVector();
	}

	if (!Road->FindLane(Owner->GetActorLocation(), GetOwnerHeading(), Query, Start, Ignored)
		|| !Road->FindLane(Goal, GoalHeading, Query, End, Ignored))
	{
		UE_LOG(LogBendsRoad, Verbose, TEXT("[Route] Replan (%s): no lane near the start or the goal."), Reason);
		return false;
	}

	FBendsRoute NewRoute;
	if (!Road->FindRoute(Start, End, Query, NewRoute))
	{
		return false;
	}

	UE_LOG(LogBendsRoad, Log, TEXT("[Route] Replan (%s): %.0f m, %d lanes."), Reason, NewRoute.Length / 100.f, NewRoute.Spans.Num());

	Route = MoveTemp(NewRoute);
	Progress = 0.f;
	SpanHint = 0;
	LeaveStartTime = -1.0;
	PlannedGoal = Goal;

	RouteChanged.Broadcast(Route);
	SetState(EBendsRouteState::OnRoute);
	return true;
}

void UBendsRouteFollowerComponent::Evaluate()
{
	const UWorld* World = GetWorld();
	const UBendsRoadSubsystem* Road = UBendsRoadSubsystem::Get(this);
	const AActor* Owner = GetOwner();
	if (!World || !Road || !Owner || !bHasDestination)
	{
		return;
	}

	const double Now = World->GetTimeSeconds();

	// 動く目的地（追跡）：ときどき、目的地が動いていれば引き直す
	if (TargetActor.IsValid() && Now - LastReplanTime >= TargetReplanInterval
		&& FVector::Dist(TargetActor->GetActorLocation(), PlannedGoal) > TargetMoveTolerance)
	{
		Replan(TEXT("target moved"));
	}

	if (!Route.IsValid())
	{
		if (Now - LastReplanTime >= RerouteInterval)
		{
			Replan(TEXT("no route"));
		}
		return;
	}

	const FBendsRouteQuery Query = MakeQuery();
	const FVector Location = Owner->GetActorLocation();

	// 1. 近くの車線
	FZoneGraphLaneLocation Lane;
	float LaneDistance = 0.f;
	if (!Road->FindLane(Location, GetOwnerHeading(), Query, Lane, LaneDistance))
	{
		SetState(EBendsRouteState::OffRoad);
		return;
	}

	// 2〜4. ルートの車線か、横のずれ、進み具合
	float RouteDistance = 0.f;
	int32 Span = INDEX_NONE;
	const bool bOnLane = LaneDistance <= Road->GetLaneWidth(Lane.LaneHandle) * 0.5f + LateralTolerance;
	const bool bOnRoute = bOnLane
		&& Road->LocateOnRoute(Route, Lane, SpanHint, 100.f, RouteDistance, Span)
		&& RouteDistance >= Progress - BacktrackTolerance;

	if (bOnRoute)
	{
		Progress = RouteDistance;
		SpanHint = Span;
		LeaveStartTime = -1.0;
		SetState(GetRemainingDistance() <= ArriveDistance ? EBendsRouteState::Arrived : EBendsRouteState::OnRoute);
		return;
	}

	// 外れかけ：猶予の間は線をそのまま
	if (LeaveStartTime < 0.0)
	{
		LeaveStartTime = Now;
	}

	float NearestRouteDistance = 0.f;
	const float Away = Route.GetDistanceTo(Location, NearestRouteDistance);
	if (Now - LeaveStartTime < LeaveGraceTime && Away < OffRouteDistance)
	{
		SetState(EBendsRouteState::Leaving);
		return;
	}

	// 外れた：探し直す
	SetState(EBendsRouteState::OffRoute);
	if (Now - LastReplanTime >= RerouteInterval)
	{
		Replan(TEXT("off route"));
	}
}

void UBendsRouteFollowerComponent::SetState(EBendsRouteState NewState)
{
	if (State == NewState)
	{
		return;
	}

	const EBendsRouteState Old = State;
	State = NewState;
	UE_LOG(LogBendsRoad, Verbose, TEXT("[Route] State %d -> %d"), static_cast<int32>(Old), static_cast<int32>(NewState));
	StateChanged.Broadcast(NewState, Old);
}

