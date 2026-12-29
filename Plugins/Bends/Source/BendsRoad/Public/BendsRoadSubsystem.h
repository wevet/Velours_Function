// Copyright 2022 wevet works All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "BendsRouteTypes.h"
#include "BendsRoadSubsystem.generated.h"

class UZoneGraphSubsystem;
struct FZoneGraphStorage;

/**
 * ZoneGraph の車線で、車線を探す、道を探す、ルートの上かを調べる。
 * Mass の外の車（プレイヤー、台本で走る車）と、BendsMass の両方が使う。
 */
UCLASS()
class BENDSROAD_API UBendsRoadSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static UBendsRoadSubsystem* Get(const UObject* WorldContext);

	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

	// タグの名前（Project Settings > ZoneGraph の Tags）から絞り込みを作る
	FZoneGraphTagFilter MakeTagFilter(FName TagName) const;

	// 近くの車線。Forward があれば向きの合う車線にする（反対車線なら、同じ道の逆向きの車線へ）。OutDistance は車線の中心からの距離
	bool FindLane(const FVector& Location, const FVector& Forward, const FBendsRouteQuery& Query,
		FZoneGraphLaneLocation& OutLocation, float& OutDistance) const;

	// Start から Goal までの道（A*）。車線の Outgoing と、同じ向きの隣の車線（車線変更）をたどる
	bool FindRoute(const FZoneGraphLaneLocation& Start, const FZoneGraphLaneLocation& Goal, const FBendsRouteQuery& Query,
		FBendsRoute& OutRoute) const;

	// Location がルートの上か（ルートの車線か、同じ向きの隣の車線）。上ならルートの上の距離と区間
	// HintSpan の近くから探し、なければ全部を探す
	bool LocateOnRoute(const FBendsRoute& Route, const FZoneGraphLaneLocation& Location, int32 HintSpan, float Tolerance,
		float& OutRouteDistance, int32& OutSpan) const;

	float GetLaneWidth(const FZoneGraphLaneHandle& Lane) const;

private:
	UZoneGraphSubsystem* GetZoneGraph() const;
	const FZoneGraphStorage* GetStorage(const FZoneGraphLaneHandle& Lane) const;

	// 同じ道の隣の車線か（bSameDirection なら同じ向きだけ）
	bool AreAdjacent(const FZoneGraphLaneHandle& From, const FZoneGraphLaneHandle& To, bool bSameDirection) const;

	void SampleRoute(FBendsRoute& Route, float Step) const;

	static uint64 MakeKey(const FZoneGraphLaneHandle& Lane);
};

