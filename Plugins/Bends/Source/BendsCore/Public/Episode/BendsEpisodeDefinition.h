// Copyright 2022 wevet works All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "BendsEpisodeDefinition.generated.h"

class UBendsEpisodeRule;
class UDataLayerAsset;
class UDataTable;
class UStringTable;

/**
* Section (a group of locations). When you restart, reload this Data Layer.
*/
USTRUCT(BlueprintType)
struct BENDSCORE_API FBendsSectionDefinition
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Section", meta = (Categories = "Bends.Section"))
	FGameplayTag Section;

	// このセクションのアクター（敵、ドア、インタラクトの対象など）を入れた Data Layer
	UPROPERTY(EditAnywhere, Category = "Section")
	TArray<TObjectPtr<const UDataLayerAsset>> DataLayers;

	// 地点の指定がないときに使う地点
	UPROPERTY(EditAnywhere, Category = "Section", meta = (Categories = "Bends.Point"))
	FGameplayTag DefaultPoint;
};

/** エピソードの開始時の環境。開始時の値で、その後は時間帯の制御で変化する */
USTRUCT(BlueprintType)
struct BENDSCORE_API FBendsEnvironmentStart
{
	GENERATED_BODY()

	// 開始時刻（時。23.5 = 23:30）
	UPROPERTY(EditAnywhere, Category = "Environment", meta = (ClampMin = 0.0, ClampMax = 24.0))
	float TimeOfDay = 22.f;

	// 天気のプリセット（Ultra Dynamic Weather 側の名前。橋渡しのアクターが解釈する）
	UPROPERTY(EditAnywhere, Category = "Environment")
	FName WeatherPreset = NAME_None;
};

/**
 * エピソードの定義。ルールのクラス、エントリーポイント、セクション、開始時の環境。
 * Level は 1 つで、エピソードはその中の場所と Data Layer で表す。
 */
UCLASS(BlueprintType)
class BENDSCORE_API UBendsEpisodeDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Category = "Episode", meta = (Categories = "Bends.Episode"))
	FGameplayTag Episode;

	UPROPERTY(EditAnywhere, Category = "Episode")
	TSubclassOf<UBendsEpisodeRule> RuleClass;

	// エピソードを最初から始めるときの地点
	UPROPERTY(EditAnywhere, Category = "Episode", meta = (Categories = "Bends.Point"))
	FGameplayTag EntryPoint;

	// エピソードの間ずっと有効にする Data Layer（エピソード全体の配置物）
	UPROPERTY(EditAnywhere, Category = "Episode")
	TArray<TObjectPtr<const UDataLayerAsset>> EpisodeDataLayers;

	UPROPERTY(EditAnywhere, Category = "Episode")
	TArray<FBendsSectionDefinition> Sections;

	UPROPERTY(EditAnywhere, Category = "Episode")
	FBendsEnvironmentStart Environment;

	// 行名の頭文字（PR、E1 など）。セクションのタグの組み立てに使う
	UPROPERTY(EditAnywhere, Category = "Episode")
	FName BeatCode;

	// このエピソードの行（FBendsBeatRow の DataTable）
	UPROPERTY(EditAnywhere, Category = "Episode", meta = (RequiredAssetDataTags = "RowStructure=/Script/BendsCore.BendsBeatRow"))
	TSoftObjectPtr<UDataTable> BeatTable;

	// 台詞のマスター（FBendsLineRow の DataTable）と字幕の String Table
	UPROPERTY(EditAnywhere, Category = "Episode|Lines", meta = (RequiredAssetDataTags = "RowStructure=/Script/BendsDialogue.BendsLineRow"))
	TSoftObjectPtr<UDataTable> LineTable;

	UPROPERTY(EditAnywhere, Category = "Episode|Lines")
	TSoftObjectPtr<UStringTable> LineStringTable;

	const FBendsSectionDefinition* FindSection(const FGameplayTag& Section) const;

	virtual FPrimaryAssetId GetPrimaryAssetId() const override;
};

