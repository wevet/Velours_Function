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

	static const UBendsEpisodeDefinition* FindEpisode(const FGameplayTag& Episode);
	static const UBendsEpisodeDefinition* FindNextEpisode(const FGameplayTag& Episode);
};

