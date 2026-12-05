// Copyright 2022 wevet works All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "GameplayTagContainer.h"
#include "BendsCoreSettings.generated.h"

class UBendsEpisodeDefinition;

/** Bends のプロジェクト設定（Project Settings > Bends > Core） */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Core"))
class BENDSCORE_API UBendsCoreSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return TEXT("Bends"); }

	// エピソードの定義。並び順が、進む順
	UPROPERTY(Config, EditAnywhere, Category = "Episode")
	TArray<TSoftObjectPtr<UBendsEpisodeDefinition>> Episodes;

	// 暗転とカットシーンの View（世界を止める、フェードする）
	UPROPERTY(Config, EditAnywhere, Category = "Presentation", meta = (Categories = "Bends.View"))
	FGameplayTag BlackView;

	UPROPERTY(Config, EditAnywhere, Category = "Presentation", meta = (Categories = "Bends.View"))
	FGameplayTag CinematicView;

	// 暗転の出入りの時間（秒）
	UPROPERTY(Config, EditAnywhere, Category = "Presentation", meta = (ClampMin = 0.0))
	float DefaultFadeTime = 0.5f;

	// 表の短縮形に付けるタグの頭の部分
	UPROPERTY(Config, EditAnywhere, Category = "Beat|Tag Prefix")
	FString SectionTagPrefix = TEXT("Bends.Section");   // + .PR + .Voicemail

	UPROPERTY(Config, EditAnywhere, Category = "Beat|Tag Prefix")
	FString PointTagPrefix = TEXT("Bends.Point");

	UPROPERTY(Config, EditAnywhere, Category = "Beat|Tag Prefix")
	FString ViewTagPrefix = TEXT("Bends.View");

	UPROPERTY(Config, EditAnywhere, Category = "Beat|Tag Prefix")
	FString SpeakerTagPrefix = TEXT("Character.Name");

	UPROPERTY(Config, EditAnywhere, Category = "Beat|Tag Prefix")
	FString ObjectiveTagPrefix = TEXT("Bends.Objective");

	UPROPERTY(Config, EditAnywhere, Category = "Beat|Tag Prefix")
	FString TriggerTagPrefix = TEXT("Bends.Trigger");

	UPROPERTY(Config, EditAnywhere, Category = "Beat|Tag Prefix")
	FString StateTagPrefix = TEXT("Bends.State");

	UPROPERTY(Config, EditAnywhere, Category = "Beat|Tag Prefix")
	FString ActionTagPrefix = TEXT("Bends.Action");

	UPROPERTY(Config, EditAnywhere, Category = "Beat|Tag Prefix")
	FString FlagTagPrefix = TEXT("Bends.Flag");

	static const UBendsEpisodeDefinition* FindEpisode(const FGameplayTag& Episode);
	static const UBendsEpisodeDefinition* FindNextEpisode(const FGameplayTag& Episode);
};

