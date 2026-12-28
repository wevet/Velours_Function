// Copyright 2022 wevet works All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "BendsDevSettings.generated.h"

/**
 * 開発用の、自分だけの設定（Editor Preferences > Bends > Play）。
 * PIE で始めるエピソードなど。パッケージしたゲームでは使わない。
 */
UCLASS(Config = EditorPerProjectUserSettings, meta = (DisplayName = "Play"))
class BENDSCORE_API UBendsDevSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	// PIE で最初に始める本筋（BeatCode）。None なら通常どおり（予約、続きから、DefaultEpisode）
	UPROPERTY(Config, EditAnywhere, Category = "Play", meta = (GetOptions = "GetEpisodeCodes"))
	FName PlayEpisode;

	// 設定の Episodes の本筋の BeatCode（先頭は None）
	UFUNCTION()
	TArray<FName> GetEpisodeCodes() const;

	virtual FName GetContainerName() const override { return TEXT("Editor"); }
	virtual FName GetCategoryName() const override { return TEXT("Bends"); }
};
