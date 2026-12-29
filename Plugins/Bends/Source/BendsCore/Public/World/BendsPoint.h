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

	const FGameplayTag& GetEpisodeTag() const { return EpisodeTag; }
	const FBendsSectionId& GetSection() const { return Section; }
	int32 GetPointIndex() const { return PointIndex; }
	UWorldPartitionStreamingSourceComponent* GetStreamingSource() const { return StreamingSource; }

#if WITH_EDITOR
	virtual void OnConstruction(const FTransform& Transform) override;
#endif


protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	// どのエピソードの地点か
	UPROPERTY(EditInstanceOnly, Category = "Bends", meta = (Categories = "Bends.Episode"))
	FGameplayTag EpisodeTag;

	// どのセクションの地点か（Start、Phase + 番号、End）
	UPROPERTY(EditInstanceOnly, Category = "Bends")
	FBendsSectionId Section;

	// セクションの中の番号。0 がセクションの既定の地点
	UPROPERTY(EditInstanceOnly, Category = "Bends", meta = (ClampMin = 0))
	int32 PointIndex = 0;

	UPROPERTY(VisibleAnywhere, Category = "Bends")
	TObjectPtr<UWorldPartitionStreamingSourceComponent> StreamingSource;

#if WITH_EDITORONLY_DATA
	UPROPERTY()
	TObjectPtr<class UArrowComponent> Arrow;

	UPROPERTY()
	TObjectPtr<class UCapsuleComponent> Capsule;

	UPROPERTY()
	TObjectPtr<class UTextRenderComponent> Label;
#endif

private:
#if WITH_EDITOR
	void UpdateEditorVisuals();
#endif

};

