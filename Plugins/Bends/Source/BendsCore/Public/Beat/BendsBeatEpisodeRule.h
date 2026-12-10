// Copyright 2022 wevet works All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Episode/BendsEpisodeRule.h"
#include "Beat/BendsBeatScript.h"
#include "WorldPartition/DataLayer/DataLayerInstance.h"
#include "BendsBeatEpisodeRule.generated.h"

class UDataLayerAsset;
class APawn;

/**
 * 進行の表（CSV）で進むエピソードのルール。本筋にもサブにも使う。
 * エピソードの定義から表を読み、Start、Phase1〜N、End のそれぞれに UBendsPhaseDriver_Beats を登録する。
 * セクションが変わるときに Data Layer を切り替え、エピソードの始まり（と再開）でプレイヤーを地点に置く。
 * サブのときは、終わったら操作するキャラクターと位置を元に戻す。
 */
UCLASS()
class BENDSCORE_API UBendsBeatEpisodeRule : public UBendsEpisodeRule
{
	GENERATED_BODY()

public:
	const FBendsBeatScript& GetScript() const { return Script; }

	virtual void Shutdown() override;

protected:
	virtual void BuildSections() override;
	virtual void OnEpisodeBegin() override;
	virtual void OnEpisodeResumed() override;
	virtual void OnSectionEntered(const FBendsSectionId& Section) override;

private:
	void LoadLines() const;

	void ApplySectionDataLayers(const FBendsSectionId& Section);
	void SetDataLayers(const TArray<TObjectPtr<const UDataLayerAsset>>& Layers, EDataLayerRuntimeState State) const;
	void SetDataLayer(const UDataLayerAsset* Layer, EDataLayerRuntimeState State) const;

	void PreparePlayer(const FBendsSectionId& Section, int32 PointIndex);
	void RestorePlayer();

	FBendsBeatScript Script;
	FBendsSectionId ActiveLayerSection;
	bool bPlayerPlaced = false;

	// このエピソードのために出したポーンと、その前に操作していたポーン（サブなら戻す）
	TWeakObjectPtr<APawn> EpisodePawn;
	TWeakObjectPtr<APawn> PreviousPawn;

	// サブで同じポーンを動かしたとき、戻す位置
	bool bHasReturnTransform = false;
	FVector ReturnLocation = FVector::ZeroVector;
	FRotator ReturnRotation = FRotator::ZeroRotator;
};

