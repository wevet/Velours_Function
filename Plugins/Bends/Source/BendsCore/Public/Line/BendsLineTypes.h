// Copyright 2022 wevet works All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "GameplayTagContainer.h"
#include "BendsLineTypes.generated.h"

class USoundBase;
class UAnimSequence;
class USceneComponent;
class AActor;


/** 
* 台詞の種類。字幕の出し方とダッキングに使う 
*/
UENUM(BlueprintType)
enum class EBendsVoiceChannel : uint8
{
	Main,		// 物語の台詞。常に字幕
	Ambient,	// 背後の会話。メインの合間に字幕
	Bark,		// 一言（掛け声など）
	Title,		// タイトル（音声なし。常に表示）
	Caption,	// 場所、時刻などの表示（音声なし。常に表示）
};

/**
 * A single row (DataTable) containing the dialogue master. The row name is LineId.
 * The subtitle text is retrieved from the String Table (key = LineId). 
 * Text is the original text and serves as a fallback when the String Table is not available.
 */
USTRUCT(BlueprintType)
struct BENDSCORE_API FBendsLineRow : public FTableRowBase
{
	GENERATED_BODY()

	// 進行の表の行名。この行に入ったら流す
	UPROPERTY(EditAnywhere, Category = "Line")
	FName Beat{NAME_None};

	// 話者（Character.Name.EmmaMarlow の短縮。EmmaMarlow と書く）
	UPROPERTY(EditAnywhere, Category = "Line")
	FName Speaker{ NAME_None };

	// 原文（英語）。実行時は String Table を優先する
	UPROPERTY(EditAnywhere, Category = "Line")
	FString Text;

	// 演技の指示（収録の台本用）
	UPROPERTY(EditAnywhere, Category = "Line")
	FString Delivery;

	// 表情（Bends.Expression の短縮）
	UPROPERTY(EditAnywhere, Category = "Line")
	FName Expression{ NAME_None };

	// 長さの上書き（秒）。0 なら音声の長さ、音声がなければ文字数から計算
	UPROPERTY(EditAnywhere, Category = "Line")
	float Duration = 0.f;

	UPROPERTY(EditAnywhere, Category = "Line")
	FString Note;

	// 英語の音声（空なら字幕だけ。長さは文字数から計算）
	UPROPERTY(EditAnywhere, Category = "Line")
	TSoftObjectPtr<USoundBase> Voice;

	// 顔のアニメーション（MetaHuman のリップシンクで作ったもの）
	UPROPERTY(EditAnywhere, Category = "Line")
	TSoftObjectPtr<UAnimSequence> FacialAnim;

	UPROPERTY(EditAnywhere, Category = "Line")
	EBendsVoiceChannel Channel = EBendsVoiceChannel::Main;

	// 音の加工（空、Phone、Radio など。設定の FilterSoundClasses の名前）
	UPROPERTY(EditAnywhere, Category = "Line")
	FName Filter = NAME_None;
};

/** 
 * 実行時の台詞（字幕、音声、顔のアニメーションを解決済み）
 * 
 */
struct BENDSCORE_API FBendsLine
{
	FName LineId;
	FName Beat;
	FGameplayTag Speaker;
	FGameplayTag Expression;
	FText Subtitle; // 今の言語の字幕
	TSoftObjectPtr<USoundBase> Voice;          // DataTable で指定
	TSoftObjectPtr<UAnimSequence> FacialAnim;  // DataTable で指定
	float DurationOverride = 0.f;

	EBendsVoiceChannel Channel = EBendsVoiceChannel::Main;
	FName Filter = NAME_None;

	// 長さ：上書き → 音声 → 文字数の順
	float ResolveDuration() const;
};


/** 
* 台詞が始まったときの情報（字幕、会話の画面、顔のアニメーションが受け取る）
*/
struct FBendsVoiceLineEvent
{
	int32 ConversationId = INDEX_NONE;
	const FBendsLine* Line = nullptr; // 通知の間だけ有効
	TWeakObjectPtr<AActor> SpeakerActor;       // 話者のアクター（登録されていなければ null）
	TWeakObjectPtr<USceneComponent> Emitter;   // 3D のときの音の出どころ
	bool b2D = false;
	float Duration = 0.f;
};

