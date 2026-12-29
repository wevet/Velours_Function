// Copyright 2022 wevet works All Rights Reserved.

#include "BendsRoadSubsystem.h"
#include "BendsRoad.h"
#include "Engine/World.h"
#include "ZoneGraphSubsystem.h"
#include "ZoneGraphTypes.h"
#include "Algo/Reverse.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(BendsRoadSubsystem)

namespace BendsRoad
{
	bool HasLinkFlag(const FZoneLaneLinkData& Link, EZoneLaneLinkFlags Flag)
	{
		return (static_cast<uint8>(Link.Flags) & static_cast<uint8>(Flag)) != 0;
	}
}

UBendsRoadSubsystem* UBendsRoadSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	return World ? World->GetSubsystem<UBendsRoadSubsystem>() : nullptr;
}

bool UBendsRoadSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

UZoneGraphSubsystem* UBendsRoadSubsystem::GetZoneGraph() const
{
	const UWorld* World = GetWorld();
	return World ? World->GetSubsystem<UZoneGraphSubsystem>() : nullptr;
}

const FZoneGraphStorage* UBendsRoadSubsystem::GetStorage(const FZoneGraphLaneHandle& Lane) const
{
	const UZoneGraphSubsystem* ZoneGraph = GetZoneGraph();
	const FZoneGraphStorage* Storage = ZoneGraph && Lane.IsValid() ? ZoneGraph->GetZoneGraphStorage(Lane.DataHandle) : nullptr;
	return Storage && Storage->Lanes.IsValidIndex(Lane.Index) ? Storage : nullptr;
}

uint64 UBendsRoadSubsystem::MakeKey(const FZoneGraphLaneHandle& Lane)
{
	return (static_cast<uint64>(Lane.DataHandle.Index) << 32) | static_cast<uint32>(Lane.Index);
}

FZoneGraphTagFilter UBendsRoadSubsystem::MakeTagFilter(FName TagName) const
{
	FZoneGraphTagFilter Filter;
	if (const UZoneGraphSubsystem* ZoneGraph = GetZoneGraph())
	{
		const FZoneGraphTag Tag = ZoneGraph->GetTagByName(TagName);
		if (Tag != FZoneGraphTag::None)
		{
			Filter.AnyTags.Add(Tag);
		}
		else
		{
			UE_LOG(LogBendsRoad, Warning, TEXT("[Road] ZoneGraph tag %s not found."), *TagName.ToString());
		}
	}
	return Filter;
}

float UBendsRoadSubsystem::GetLaneWidth(const FZoneGraphLaneHandle& Lane) const
{
	const FZoneGraphStorage* Storage = GetStorage(Lane);
	return Storage ? Storage->Lanes[Lane.Index].Width : 0.f;
}

bool UBendsRoadSubsystem::AreAdjacent(const FZoneGraphLaneHandle& From, const FZoneGraphLaneHandle& To, bool bSameDirection) const
{
	if (!(From.DataHandle == To.DataHandle))
	{
		return false;
	}

	const FZoneGraphStorage* Storage = GetStorage(From);
	if (!Storage)
	{
		return false;
	}

	const FZoneLaneData& Lane = Storage->Lanes[From.Index];
	for (int32 LinkIndex = Lane.LinksBegin; LinkIndex < Lane.LinksEnd; ++LinkIndex)
	{
		const FZoneLaneLinkData& Link = Storage->LaneLinks[LinkIndex];
		if (Link.Type == EZoneLaneLinkType::Adjacent && Link.DestLaneIndex == To.Index
			&& (!bSameDirection || !BendsRoad::HasLinkFlag(Link, EZoneLaneLinkFlags::OppositeDirection)))
		{
			return true;
		}
	}
	return false;
}

bool UBendsRoadSubsystem::FindLane(const FVector& Location, const FVector& Forward, const FBendsRouteQuery& Query,
	FZoneGraphLaneLocation& OutLocation, float& OutDistance) const
{
	UZoneGraphSubsystem* ZoneGraph = GetZoneGraph();
	if (!ZoneGraph)
	{
		return false;
	}

	const FBox Bounds = FBox::BuildAABB(Location, FVector(Query.SearchRadius));
	FZoneGraphLaneLocation Nearest;
	float DistanceSq = 0.f;
	if (!ZoneGraph->FindNearestLane(Bounds, Query.TagFilter, Nearest, DistanceSq))
	{
		return false;
	}

	// 向きが逆なら、同じ道の逆向きの車線から探す
	if (!Forward.IsNearlyZero() && FVector::DotProduct(Nearest.Direction, Forward) < 0.f)
	{
		if (const FZoneGraphStorage* Storage = GetStorage(Nearest.LaneHandle))
		{
			const FZoneLaneData& Lane = Storage->Lanes[Nearest.LaneHandle.Index];
			FZoneGraphLaneLocation Best;
			float BestSq = TNumericLimits<float>::Max();

			for (int32 LinkIndex = Lane.LinksBegin; LinkIndex < Lane.LinksEnd; ++LinkIndex)
			{
				const FZoneLaneLinkData& Link = Storage->LaneLinks[LinkIndex];
				if (Link.Type != EZoneLaneLinkType::Adjacent || !BendsRoad::HasLinkFlag(Link, EZoneLaneLinkFlags::OppositeDirection))
				{
					continue;
				}

				const FZoneGraphLaneHandle Other(Link.DestLaneIndex, Nearest.LaneHandle.DataHandle);
				FZoneGraphLaneLocation Candidate;
				float CandidateSq = 0.f;
				if (ZoneGraph->FindNearestLocationOnLane(Other, Bounds, Candidate, CandidateSq) && CandidateSq < BestSq)
				{
					Best = Candidate;
					BestSq = CandidateSq;
				}
			}

			if (Best.LaneHandle.IsValid())
			{
				Nearest = Best;
				DistanceSq = BestSq;
			}
		}
	}

	OutLocation = Nearest;
	OutDistance = FMath::Sqrt(DistanceSq);
	return true;
}

bool UBendsRoadSubsystem::FindRoute(const FZoneGraphLaneLocation& Start, const FZoneGraphLaneLocation& Goal, const FBendsRouteQuery& Query,
	FBendsRoute& OutRoute) const
{
	OutRoute.Reset();

	UZoneGraphSubsystem* ZoneGraph = GetZoneGraph();
	if (!ZoneGraph || !Start.LaneHandle.IsValid() || !Goal.LaneHandle.IsValid())
	{
		return false;
	}
	if (!(Start.LaneHandle.DataHandle == Goal.LaneHandle.DataHandle))
	{
		UE_LOG(LogBendsRoad, Warning, TEXT("[Road] Start and goal are in different ZoneGraph data."));
		return false;
	}

	const FZoneGraphStorage* Storage = GetStorage(Start.LaneHandle);
	if (!Storage)
	{
		return false;
	}

	struct FNode
	{
		FZoneGraphLaneHandle Lane;
		float Entry = 0.f;		// この車線に入った距離
		float Length = 0.f;
		float G = 0.f;
		float F = 0.f;
		int32 Parent = INDEX_NONE;
		float ParentExit = 0.f;	// 親の車線を出た距離
	};

	TArray<FNode> Nodes;
	TArray<int32> Open;
	TSet<uint64> Closed;
	const auto Predicate = [&Nodes](int32 A, int32 B) { return Nodes[A].F < Nodes[B].F; };

	const auto Push = [&](const FZoneGraphLaneHandle& Lane, float Entry, float G, int32 Parent, float ParentExit)
	{
		if (Closed.Contains(MakeKey(Lane)))
		{
			return;
		}

		float Length = 0.f;
		if (!ZoneGraph->GetLaneLength(Lane, Length))
		{
			return;
		}

		FNode Node;
		Node.Lane = Lane;
		Node.Entry = FMath::Clamp(Entry, 0.f, Length);
		Node.Length = Length;
		Node.G = G;
		Node.Parent = Parent;
		Node.ParentExit = ParentExit;

		FZoneGraphLaneLocation At;
		ZoneGraph->CalculateLocationAlongLane(Lane, Node.Entry, At);
		Node.F = G + FVector::Dist(At.Position, Goal.Position);

		const int32 Index = Nodes.Add(Node);
		Open.HeapPush(Index, Predicate);
	};

	Push(Start.LaneHandle, Start.DistanceAlongLane, 0.f, INDEX_NONE, 0.f);

	int32 Found = INDEX_NONE;
	while (Open.Num() > 0 && Nodes.Num() < Query.MaxNodes)
	{
		int32 Current = INDEX_NONE;
		Open.HeapPop(Current, Predicate);
		const FNode Node = Nodes[Current]; // Nodes は伸びるので写す

		const uint64 Key = MakeKey(Node.Lane);
		if (Closed.Contains(Key))
		{
			continue;
		}

		// 着いた（同じ車線で、目的地より手前から入った）
		if (Node.Lane == Goal.LaneHandle && Node.Entry <= Goal.DistanceAlongLane + KINDA_SMALL_NUMBER)
		{
			Found = Current;
			break;
		}

		// 出発の車線は閉じない（目的地が同じ車線の後ろにあるとき、回って戻ってこられるように）
		if (Current != 0)
		{
			Closed.Add(Key);
		}

		const FZoneLaneData& Lane = Storage->Lanes[Node.Lane.Index];
		for (int32 LinkIndex = Lane.LinksBegin; LinkIndex < Lane.LinksEnd; ++LinkIndex)
		{
			const FZoneLaneLinkData& Link = Storage->LaneLinks[LinkIndex];
			const FZoneGraphLaneHandle Dest(Link.DestLaneIndex, Node.Lane.DataHandle);

			if (Link.Type == EZoneLaneLinkType::Outgoing)
			{
				// 車線の終わりまで走って、次の車線へ
				Push(Dest, 0.f, Node.G + (Node.Length - Node.Entry), Current, Node.Length);
			}
			else if (Link.Type == EZoneLaneLinkType::Adjacent && !BendsRoad::HasLinkFlag(Link, EZoneLaneLinkFlags::OppositeDirection))
			{
				// 車線変更（同じ割合の位置へ）
				float DestLength = 0.f;
				if (ZoneGraph->GetLaneLength(Dest, DestLength))
				{
					const float Entry = Node.Length > KINDA_SMALL_NUMBER ? Node.Entry / Node.Length * DestLength : 0.f;
					Push(Dest, Entry, Node.G + Query.LaneChangeCost, Current, Node.Entry);
				}
			}
		}
	}

	if (Found == INDEX_NONE)
	{
		UE_LOG(LogBendsRoad, Warning, TEXT("[Road] No route found (%d nodes)."), Nodes.Num());
		return false;
	}

	// 後ろからたどって区間にする（長さのない区間＝車線変更した元の車線は入れない）
	TArray<FBendsRouteSpan> Spans;
	float Exit = Goal.DistanceAlongLane;
	for (int32 Index = Found; Index != INDEX_NONE; Index = Nodes[Index].Parent)
	{
		const FNode& Node = Nodes[Index];
		if (Exit - Node.Entry > 1.f)
		{
			FBendsRouteSpan Span;
			Span.Lane = Node.Lane;
			Span.StartDistance = Node.Entry;
			Span.EndDistance = Exit;
			Spans.Add(Span);
		}
		Exit = Node.ParentExit;
	}
	Algo::Reverse(Spans);

	float RouteStart = 0.f;
	for (FBendsRouteSpan& Span : Spans)
	{
		Span.RouteStart = RouteStart;
		RouteStart += Span.GetLength();
	}

	OutRoute.Spans = MoveTemp(Spans);
	OutRoute.Length = RouteStart;
	OutRoute.Goal = Goal.Position;
	SampleRoute(OutRoute, Query.SampleStep);
	return OutRoute.IsValid();
}

void UBendsRoadSubsystem::SampleRoute(FBendsRoute& Route, float Step) const
{
	UZoneGraphSubsystem* ZoneGraph = GetZoneGraph();
	if (!ZoneGraph)
	{
		return;
	}

	Step = FMath::Max(Step, 50.f);
	for (const FBendsRouteSpan& Span : Route.Spans)
	{
		for (float Distance = Span.StartDistance; ; Distance += Step)
		{
			const float Clamped = FMath::Min(Distance, Span.EndDistance);
			FZoneGraphLaneLocation Location;
			if (ZoneGraph->CalculateLocationAlongLane(Span.Lane, Clamped, Location)
				&& (Route.Points.Num() == 0 || FVector::DistSquared(Route.Points.Last(), Location.Position) > 1.f))
			{
				Route.Points.Add(Location.Position);
				Route.PointDistances.Add(Span.RouteStart + (Clamped - Span.StartDistance));
			}

			if (Clamped >= Span.EndDistance)
			{
				break;
			}
		}
	}
}

bool UBendsRoadSubsystem::LocateOnRoute(const FBendsRoute& Route, const FZoneGraphLaneLocation& Location, int32 HintSpan, float Tolerance,
	float& OutRouteDistance, int32& OutSpan) const
{
	UZoneGraphSubsystem* ZoneGraph = GetZoneGraph();
	if (!ZoneGraph || Route.Spans.Num() == 0)
	{
		return false;
	}

	const auto TrySpan = [&](int32 Index) -> bool
	{
		const FBendsRouteSpan& Span = Route.Spans[Index];
		float LaneDistance = -1.f;

		if (Span.Lane == Location.LaneHandle)
		{
			LaneDistance = Location.DistanceAlongLane;
		}
		else if (AreAdjacent(Span.Lane, Location.LaneHandle, true))
		{
			// 隣の車線は、同じ割合の位置に置き換える
			float SpanLength = 0.f;
			float OtherLength = 0.f;
			if (ZoneGraph->GetLaneLength(Span.Lane, SpanLength) && ZoneGraph->GetLaneLength(Location.LaneHandle, OtherLength) && OtherLength > KINDA_SMALL_NUMBER)
			{
				LaneDistance = Location.DistanceAlongLane / OtherLength * SpanLength;
			}
		}

		if (LaneDistance < 0.f || LaneDistance < Span.StartDistance - Tolerance || LaneDistance > Span.EndDistance + Tolerance)
		{
			return false;
		}

		OutRouteDistance = Span.RouteStart + FMath::Clamp(LaneDistance - Span.StartDistance, 0.f, Span.GetLength());
		OutSpan = Index;
		return true;
	};

	// 今の区間の近くから
	if (Route.Spans.IsValidIndex(HintSpan))
	{
		const int32 First = FMath::Max(0, HintSpan - 2);
		const int32 Last = FMath::Min(Route.Spans.Num() - 1, HintSpan + 8);
		for (int32 Index = First; Index <= Last; ++Index)
		{
			if (TrySpan(Index))
			{
				return true;
			}
		}
	}

	// なければ全部（近道で先の区間に入ったとき）
	for (int32 Index = 0; Index < Route.Spans.Num(); ++Index)
	{
		if (TrySpan(Index))
		{
			return true;
		}
	}
	return false;
}

