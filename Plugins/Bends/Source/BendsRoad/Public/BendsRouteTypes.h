// Copyright 2022 wevet works All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "ZoneGraphTypes.h"

/** ルートに対する今の状態 */
enum class EBendsRouteState : uint8
{
	None,		// 目的地がない
	OnRoute,	// ルートの上
	Leaving,	// 外れかけ（猶予の間。線はそのまま）
	OffRoute,	// 外れた（探し直す）
	OffRoad,	// 近くに車線がない（駐車場、空き地など。探し直さない）
	Arrived,	// 着いた
};

/** ルートの 1 区間（1 本の車線の、どこからどこまで） */
struct FBendsRouteSpan
{
	FZoneGraphLaneHandle Lane;
	float StartDistance = 0.f;	// 車線の上の距離
	float EndDistance = 0.f;
	float RouteStart = 0.f;		// ルートの始まりからの距離

	float GetLength() const { return EndDistance - StartDistance; }
};

/** 車線の並びと、描くための点 */
struct BENDSROAD_API FBendsRoute
{
	TArray<FBendsRouteSpan> Spans;
	TArray<FVector> Points;			// 車線の上の点（SampleStep おき）
	TArray<float> PointDistances;	// 各点のルートの上の距離
	float Length = 0.f;
	FVector Goal = FVector::ZeroVector;

	bool IsValid() const { return Spans.Num() > 0 && Points.Num() >= 2; }
	void Reset();

	// ルートの上の距離の位置
	FVector GetLocationAt(float Distance) const;

	// ルートの線からの距離。OutRouteDistance にいちばん近い点のルートの上の距離
	float GetDistanceTo(const FVector& Location, float& OutRouteDistance) const;
};

/** 道を探すときの条件 */
struct FBendsRouteQuery
{
	FZoneGraphTagFilter TagFilter;
	float SearchRadius = 1500.f;	// 車線を探す半径
	float LaneChangeCost = 2000.f;	// 車線変更の重み（cm 相当）
	float SampleStep = 300.f;		// 描く点の間隔
	int32 MaxNodes = 20000;
};

