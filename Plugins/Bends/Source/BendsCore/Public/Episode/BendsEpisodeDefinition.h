// Copyright 2022 wevet works All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "Episode/BendsSectionId.h"
#include "World/BendsWeatherTypes.h"
#include "BendsEpisodeDefinition.generated.h"

class UBendsEpisodeRule;
class UDataLayerAsset;
class UDataTable;
class UStringTable;
class APawn;

/**
 * Section (a group of locations). When resuming, reload this Data Layer.
 */
USTRUCT(BlueprintType)
struct BENDSCORE_API FBendsSectionDefinition
{
	GENERATED_BODY()

	// このセクションのアクター（敵、ドア、インタラクトの対象など）を入れた Data Layer
	UPROPERTY(EditAnywhere, Category = "Section")
	TArray<TObjectPtr<const UDataLayerAsset>> DataLayers;
};

/**
* エピソードの種類
*/
UENUM(BlueprintType)
enum class EBendsEpisodeKind : uint8
{
	Main,	// 本筋。設定の Episodes に並べる
	Sub,	// サブ。設定の SubEpisodes に並べる
};

/** 
 * エピソードの環境。始めたい時間帯、エピソードの間の世界の時刻の進み方、天気。
 */
USTRUCT(BlueprintType)
struct BENDSCORE_API FBendsEnvironmentStart
{
	GENERATED_BODY()

	// 始めたい時間帯を使う。外なら、始める前に世界の時刻を StartFrom まで進める
	UPROPERTY(EditAnywhere, Category = "Environment")
	bool bUseStartWindow = false;

	// 始めたい時間帯（時。23.5 = 23:30）。From > To なら日付をまたぐ（22 → 4）。同じなら、その時刻まで進める
	UPROPERTY(EditAnywhere, Category = "Environment", meta = (EditCondition = "bUseStartWindow", ClampMin = 0.0, ClampMax = 24.0))
	float StartFrom = 22.f;

	UPROPERTY(EditAnywhere, Category = "Environment", meta = (EditCondition = "bUseStartWindow", ClampMin = 0.0, ClampMax = 24.0))
	float StartTo = 4.f;

	// エピソードの間の世界の時刻の速さ。負なら設定の WorldTimeScale、0 なら止める
	UPROPERTY(EditAnywhere, Category = "Environment")
	float WorldTimeScale = -1.f;

	// 作戦の時計が動いている間、世界の時刻を作戦の時計に合わせる（EP1 など）
	UPROPERTY(EditAnywhere, Category = "Environment")
	bool bFollowOperationClock = false;

	// 始めるときの天気。Keep なら前のエピソードの天気のまま
	UPROPERTY(EditAnywhere, Category = "Environment")
	EBendsWeather Weather = EBendsWeather::Keep;

	// 天気を移す時間（秒）。0 ならすぐ
	UPROPERTY(EditAnywhere, Category = "Environment", meta = (ClampMin = 0.0))
	float WeatherTransitionTime = 0.f;
};

/**
 * Definition of an episode: rule classes, sections (Start, Phase 1–N, End), initial environment, and tables.
 * There is only one Level, and episodes are represented by their location within it and by the Data Layer.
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

	UPROPERTY(EditAnywhere, Category = "Episode")
	EBendsEpisodeKind Kind = EBendsEpisodeKind::Main;

	// 発生元。人（Character.Name.*）でも、物や場所のタグでもよい。
	// 同じ発生元のサブは、途中（Playing か Held）のものが同時に 1 つまで。空なら制限しない（自分から起こすものなど）
	UPROPERTY(EditAnywhere, Category = "Episode|Sub", meta = (EditCondition = "Kind == EBendsEpisodeKind::Sub"))
	FGameplayTag Origin;

	// 先に完了している必要があるエピソード（本筋もサブも）。同じ発生元のサブの順番もこれで決める
	UPROPERTY(EditAnywhere, Category = "Episode|Sub", meta = (Categories = "Bends.Episode", EditCondition = "Kind == EBendsEpisodeKind::Sub"))
	FGameplayTagContainer RequiredEpisodes;

	// 始められる条件（E1.TookEvidence>=1、Done:SQ01 など）。空なら条件なし
	UPROPERTY(EditAnywhere, Category = "Episode|Sub", meta = (EditCondition = "Kind == EBendsEpisodeKind::Sub"))
	FString RequiredCondition;

	// 選択肢の画面の種類。空なら、本筋は Bends.Choice.Style.Main、サブは Bends.Choice.Style.Sub
	UPROPERTY(EditAnywhere, Category = "Episode", meta = (Categories = "Bends.Choice.Style"))
	FGameplayTag ChoiceStyle;

	// エピソードの間ずっと有効にする Data Layer（エピソード全体の配置物）
	UPROPERTY(EditAnywhere, Category = "Episode")
	TArray<TObjectPtr<const UDataLayerAsset>> EpisodeDataLayers;

	// エピソードの開始。最初から始めるときは、ここの 0 番の地点から
	UPROPERTY(EditAnywhere, Category = "Episode|Section")
	FBendsSectionDefinition Start;

	// フェーズ。Phases[0] が Phase1
	UPROPERTY(EditAnywhere, Category = "Episode|Section")
	TArray<FBendsSectionDefinition> Phases;

	// エピソードの終わり
	UPROPERTY(EditAnywhere, Category = "Episode|Section")
	FBendsSectionDefinition End;

	UPROPERTY(EditAnywhere, Category = "Episode")
	FBendsEnvironmentStart Environment;

	// 行名の頭文字（PR、E1 など）
	UPROPERTY(EditAnywhere, Category = "Episode")
	FName BeatCode;

	// このエピソードの行（FBendsBeatRow の DataTable）
	UPROPERTY(EditAnywhere, Category = "Episode", meta = (RequiredAssetDataTags = "RowStructure=/Script/BendsCore.BendsBeatRow"))
	TSoftObjectPtr<UDataTable> BeatTable;

	// 台詞のマスター（FBendsLineRow の DataTable）と字幕の String Table
	UPROPERTY(EditAnywhere, Category = "Episode|Lines", meta = (RequiredAssetDataTags = "RowStructure=/Script/BendsCore.BendsLineRow"))
	TSoftObjectPtr<UDataTable> LineTable;

	UPROPERTY(EditAnywhere, Category = "Episode|Lines")
	TSoftObjectPtr<UStringTable> LineStringTable;

	// 選択肢（FBendsChoiceRow の DataTable）。表示文は LineStringTable から引く
	UPROPERTY(EditAnywhere, Category = "Episode|Lines", meta = (RequiredAssetDataTags = "RowStructure=/Script/BendsCore.BendsChoiceRow"))
	TSoftObjectPtr<UDataTable> ChoiceTable;

	// 手帳の項目（FBendsNotebookRow の DataTable）
	UPROPERTY(EditAnywhere, Category = "Episode|Notebook", meta = (RequiredAssetDataTags = "RowStructure=/Script/BendsCore.BendsNotebookRow"))
	TSoftObjectPtr<UDataTable> NotebookTable;

	// 環境の表（FBendsEnvironmentRow の DataTable）。行名 = 進行の表の行名。その行に入ったときに見た目を変える
	UPROPERTY(EditAnywhere, Category = "Episode|Environment", meta = (RequiredAssetDataTags = "RowStructure=/Script/BendsCore.BendsEnvironmentRow"))
	TSoftObjectPtr<UDataTable> EnvironmentTable;

	// このエピソードで操作するキャラクター（Prologue は PaulMarlow、ほかは JoannaWren）
	UPROPERTY(EditAnywhere, Category = "Episode|Player", meta = (Categories = "Character.Name"))
	FGameplayTag PlayerCharacter;

	// 操作するポーンのクラス。エピソードの開始時に、Start の 0 番の地点に出して操作する
	UPROPERTY(EditAnywhere, Category = "Episode|Player")
	TSoftClassPtr<APawn> PlayerPawnClass;

	// このエピソードで、字幕に名前を出さない話者（Prologue の PaulMarlow など）。
	// 台詞の SpeakerDisplay が Default のときに使う
	UPROPERTY(EditAnywhere, Category = "Episode|Lines", meta = (Categories = "Character.Name"))
	FGameplayTagContainer HiddenSpeakers;

	int32 GetPhaseCount() const { return Phases.Num(); }

	// セクションの定義。Phase の番号が範囲外なら null
	const FBendsSectionDefinition* FindSection(const FBendsSectionId& Id) const;

	// 次のセクション。Start → Phase1 → ... → PhaseN → End → 無効
	FBendsSectionId GetNextSection(const FBendsSectionId& Id) const;

	// このエピソードにあるセクションか（Phase の番号が 1〜N か）
	bool IsValidSection(const FBendsSectionId& Id) const { return FindSection(Id) != nullptr; }

	virtual FPrimaryAssetId GetPrimaryAssetId() const override;
};

