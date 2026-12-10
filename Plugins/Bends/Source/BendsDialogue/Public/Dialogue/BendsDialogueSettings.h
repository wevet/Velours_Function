// Copyright 2022 wevet works All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "GameplayTagContainer.h"
#include "BendsDialogueSettings.generated.h"

class UDialogueSpeakerRoster;
class UDialogueChoiceWidget;

/**
 * Project settings for the dialogue system (Project Settings > Plugins > Bends Dialogue).
 * Saved in DefaultGame.ini.
 */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Bends Dialogue"))
class BENDSDIALOGUE_API UBendsDialogueSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UBendsDialogueSettings();

	// 話者の対応表。初回の呼び出しで読み込み、以降は保持する
	static const UDialogueSpeakerRoster* GetSpeakerRoster();

	UPROPERTY(Config, EditAnywhere, Category = "Speaker")
	TSoftObjectPtr<UDialogueSpeakerRoster> SpeakerRoster;

	// 選択肢の既定のウィジェット（画面の種類ごとの指定も、ゲーム側の登録もないとき）
	UPROPERTY(Config, EditAnywhere, Category = "Choice")
	TSoftClassPtr<UDialogueChoiceWidget> DefaultChoiceWidgetClass;

	// 画面の種類ごとのウィジェット（Bends.Choice.Style.Sub だけ別の見た目にする、など）
	UPROPERTY(Config, EditAnywhere, Category = "Choice", meta = (ForceInlineRow, Categories = "Bends.Choice.Style"))
	TMap<FGameplayTag, TSoftClassPtr<UDialogueChoiceWidget>> ChoiceWidgetClasses;

	// 設定のクラスから作ったウィジェットの重なりの順
	UPROPERTY(Config, EditAnywhere, Category = "Choice")
	int32 ChoiceWidgetZOrder = 50;


#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif

private:
	// 読み込んだ対応表がGCされないように保持する
	UPROPERTY(Transient)
	TObjectPtr<UDialogueSpeakerRoster> LoadedRoster;
};

