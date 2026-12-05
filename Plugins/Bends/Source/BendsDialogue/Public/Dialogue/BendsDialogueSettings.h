// Copyright 2022 wevet works All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "BendsDialogueSettings.generated.h"

class UDialogueSpeakerRoster;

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

	// 話者と表情のタグの頭の部分
	UPROPERTY(Config, EditAnywhere, Category = "Lines")
	FString SpeakerTagPrefix = TEXT("Character.Name");

	UPROPERTY(Config, EditAnywhere, Category = "Lines")
	FString ExpressionTagPrefix = TEXT("Dialogue.Expression");

	/**
	* 音声の置き場所（<Root>/<Episode>/VO_<LineId>）
	* tool 一括割り当てで使う想定
	*/
	UPROPERTY(Config, EditAnywhere, Category = "Lines")
	FString VoiceRootPath = TEXT("/Game/Audio/VO/EN");

	/**
	* Face Animationの置き場所（<Root>/<Episode>/VO_<LineId>）
	* tool 一括割り当てで使う想定
	*/
	UPROPERTY(Config, EditAnywhere, Category = "Lines")
	FString FacialAnimRootPath = TEXT("/Game/Animation/Face");

	// 音声がないときの長さの計算（英語の 1 秒あたりの文字数）
	UPROPERTY(Config, EditAnywhere, Category = "Lines", meta = (ClampMin = 1.0))
	float CharactersPerSecond = 15.f;

	UPROPERTY(Config, EditAnywhere, Category = "Lines", meta = (ClampMin = 0.0))
	float MinLineDuration = 1.5f;

#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif

private:
	// 読み込んだ対応表がGCされないように保持する
	UPROPERTY(Transient)
	TObjectPtr<UDialogueSpeakerRoster> LoadedRoster;
};

