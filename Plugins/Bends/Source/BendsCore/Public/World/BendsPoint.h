// Copyright 2022 wevet works All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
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

#if WITH_EDITORONLY_DATA
	UPROPERTY()
	TObjectPtr<class UArrowComponent> Arrow;
#endif
};

