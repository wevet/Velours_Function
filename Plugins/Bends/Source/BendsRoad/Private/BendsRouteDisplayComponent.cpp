// Copyright 2022 wevet works All Rights Reserved.

#include "BendsRouteDisplayComponent.h"
#include "BendsRouteFollowerComponent.h"
#include "GameFramework/Actor.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(BendsRouteDisplayComponent)

UBendsRouteDisplayComponent::UBendsRouteDisplayComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.2f;

	// 頂点はワールドの座標で作る（持ち主と一緒に動かない）
	SetUsingAbsoluteLocation(true);
	SetUsingAbsoluteRotation(true);
	SetUsingAbsoluteScale(true);

	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetCanEverAffectNavigation(false);
	CastShadow = false;
	bUseAsyncCooking = true;
}

void UBendsRouteDisplayComponent::BeginPlay()
{
	Super::BeginPlay();

	SetWorldTransform(FTransform::Identity);
	SetVisibleInSceneCaptureOnly(bCaptureOnly);

	if (AActor* Owner = GetOwner())
	{
		Follower = Owner->FindComponentByClass<UBendsRouteFollowerComponent>();
	}

	if (Follower.IsValid())
	{
		RouteChangedHandle = Follower->OnRouteChanged().AddUObject(this, &ThisClass::HandleRouteChanged);
		Rebuild();
	}
}

void UBendsRouteDisplayComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (Follower.IsValid())
	{
		Follower->OnRouteChanged().Remove(RouteChangedHandle);
	}
	RouteChangedHandle.Reset();

	Super::EndPlay(EndPlayReason);
}

void UBendsRouteDisplayComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// 進んだら、通り過ぎたところを消す
	if (Follower.IsValid() && Follower->GetRoute().IsValid()
		&& FMath::Abs(Follower->GetProgress() - BuiltProgress) >= RebuildStep)
	{
		Rebuild();
	}
}

void UBendsRouteDisplayComponent::HandleRouteChanged(const FBendsRoute& Route)
{
	Rebuild();
}

void UBendsRouteDisplayComponent::Rebuild()
{
	ClearMeshSection(0);
	BuiltProgress = -1.f;

	if (!Follower.IsValid() || !Follower->GetRoute().IsValid())
	{
		return;
	}

	const FBendsRoute& Route = Follower->GetRoute();
	const float From = Follower->GetProgress();
	const float To = From + MaxDrawDistance;

	// 描く点（進んだところの点から先）
	TArray<FVector> Points;
	TArray<float> Distances;
	Points.Add(Route.GetLocationAt(From));
	Distances.Add(From);
	for (int32 Index = 0; Index < Route.Points.Num(); ++Index)
	{
		const float Distance = Route.PointDistances[Index];
		if (Distance <= From + 1.f)
		{
			continue;
		}
		if (Distance > To)
		{
			break;
		}
		Points.Add(Route.Points[Index]);
		Distances.Add(Distance);
	}

	if (Points.Num() < 2)
	{
		return;
	}

	TArray<FVector> Vertices;
	TArray<int32> Triangles;
	TArray<FVector> Normals;
	TArray<FVector2D> UV0;
	Vertices.Reserve(Points.Num() * 2);
	Normals.Reserve(Points.Num() * 2);
	UV0.Reserve(Points.Num() * 2);
	Triangles.Reserve((Points.Num() - 1) * 6);

	const float HalfWidth = Width * 0.5f;
	for (int32 Index = 0; Index < Points.Num(); ++Index)
	{
		const FVector Prev = Points[FMath::Max(Index - 1, 0)];
		const FVector Next = Points[FMath::Min(Index + 1, Points.Num() - 1)];
		const FVector Direction = (Next - Prev).GetSafeNormal2D();
		const FVector Right(-Direction.Y, Direction.X, 0.f);
		const FVector Center = Points[Index] + FVector(0.f, 0.f, HeightOffset);

		Vertices.Add(Center - Right * HalfWidth);
		Vertices.Add(Center + Right * HalfWidth);
		Normals.Add(FVector::UpVector);
		Normals.Add(FVector::UpVector);

		// V は進む向きの距離（矢印などを並べるとき用）
		const float V = (Distances[Index] - From) / FMath::Max(Width, 1.f);
		UV0.Add(FVector2D(0.f, V));
		UV0.Add(FVector2D(1.f, V));

		if (Index > 0)
		{
			const int32 L0 = (Index - 1) * 2;
			const int32 R0 = L0 + 1;
			const int32 L1 = Index * 2;
			const int32 R1 = L1 + 1;
			Triangles.Append({ L0, L1, R0, R0, L1, R1 });
		}
	}

	CreateMeshSection_LinearColor(0, Vertices, Triangles, Normals, UV0, TArray<FLinearColor>(), TArray<FProcMeshTangent>(), false);
	SetMaterial(0, RouteMaterial);
	BuiltProgress = From;
}

