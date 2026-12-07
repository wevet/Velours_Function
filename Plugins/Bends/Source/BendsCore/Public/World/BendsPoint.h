// Copyright 2022 wevet works All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "Episode/BendsSectionId.h"
#include "BendsPoint.generated.h"

class UWorldPartitionStreamingSourceComponent;

/**
 * Locations placed in the Level (entry points, resume points, etc.).
 * Ensure they are always loaded in the World Partition so they can be found via tags from anywhere.
 * When moving, they also serve as the source for streaming data to load the area around the destination (normally disabled).
 */
UCLASS(Blueprintable)
class BENDSCORE_API ABendsPoint : public AActor
{
	GENERATED_BODY()

public:
	ABendsPoint();

	const FGameplayTag& GetPointTag() const { return PointTag; }
	const FGameplayTag& GetSectionTag() const { return SectionTag; }
	UWorldPartitionStreamingSourceComponent* GetStreamingSource() const { return StreamingSource; }

	const FGameplayTag& GetEpisodeTag() const { return EpisodeTag; }
	const FBendsSectionId& GetSection() const { return Section; }
	int32 GetPointIndex() const { return PointIndex; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	// この地点のタグ（例：Bends.Point.EP1.Approach.Start）
	UPROPERTY(EditInstanceOnly, Category = "Bends", meta = (Categories = "Bends.Point"))
	FGameplayTag PointTag;

	// この地点が属するセクション（例：Bends.Section.EP1.Approach）
	UPROPERTY(EditInstanceOnly, Category = "Bends", meta = (Categories = "Bends.Section"))
	FGameplayTag SectionTag;

	UPROPERTY(VisibleAnywhere, Category = "Bends")
	TObjectPtr<UWorldPartitionStreamingSourceComponent> StreamingSource;

	UPROPERTY(EditInstanceOnly, Category = "Bends", meta = (Categories = "Bends.Episode"))
	FGameplayTag EpisodeTag;

	// どのセクションの地点か（Start、Phase + 番号、End）
	UPROPERTY(EditInstanceOnly, Category = "Bends")
	FBendsSectionId Section;

	// セクションの中の番号。0 がセクションの既定の地点
	UPROPERTY(EditInstanceOnly, Category = "Bends", meta = (ClampMin = 0))
	int32 PointIndex = 0;

#if WITH_EDITORONLY_DATA
	UPROPERTY()
	TObjectPtr<class UArrowComponent> Arrow;
#endif
};

