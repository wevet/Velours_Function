// Copyright 2022 wevet works All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "GameplayTagContainer.h"
#include "Episode/BendsOperationClock.h"
#include "Episode/BendsSectionId.h"
#include "BendsBeatTypes.generated.h"

/** 
* 行で起きること 
*/
UENUM(BlueprintType)
enum class EBendsBeatType : uint8
{
	Transition,   // 場面のつなぎ（暗転など）
	Dialogue,     // BendsDialogue の会話
	Voice,        // 声だけ（操作中、暗転中）
	Event,        // 演出（操作できることもある）
	Interact,     // インタラクトで進める
	Cinematic,    // カットシーン（LevelSequence）
	Branch,       // フラグで次の行を決める（時間はかからない）
};

/** 
* プレイヤーの操作 
*/
UENUM(BlueprintType)
enum class EBendsBeatInput : uint8
{
	Keep, // 前の行のまま
	Full, // 自由に操作できる
	Look, // 見回しだけ
	None, // 操作不能
};

/** 
* 行が終わる条件 
*/
UENUM(BlueprintType)
enum class EBendsBeatAdvance : uint8
{
	Time,			// Duration 秒で次へ
	DialogueEnd,	// 台詞（会話）が終わったら
	Objective,		// Complete の目標を達成したら
	Trigger,		// Complete のトリガーを受けたら
	SequenceEnd,	// カットシーンが終わったら
};

/** 
* ウィジェット（2D の UI）の操作 
*/
UENUM(BlueprintType)
enum class EBendsBeatUI : uint8
{
	Keep,	// 前の行のまま
	Off,	// ゲームの操作だけ（カーソルなし）
	Allow,	// ゲームとウィジェットの両方（カーソルあり）
	Only,	// ウィジェットだけ（カーソルあり）
};

/** 
* 分岐の比較 
*/
enum class EBendsBranchOp : uint8
{
	Equal,
	NotEqual,
	Greater,
	GreaterEqual,
	Less,
	LessEqual,
	Default,
};


/**
 * DataTable（CSV）の 1 行。列名はこの変数名と同じにする。
 * タグの列は短縮形の文字で書き、読み込むときに FBendsBeat に変換する。
 */
USTRUCT(BlueprintType)
struct BENDSCORE_API FBendsBeatRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Beat")
	int32 Order = 0;

	// Start、Phase1、Phase2 ...、End
	UPROPERTY(EditAnywhere, Category = "Beat")
	FName Section;

	UPROPERTY(EditAnywhere, Category = "Beat")
	EBendsBeatType Type = EBendsBeatType::Event;

	UPROPERTY(EditAnywhere, Category = "Beat")
	EBendsBeatUI UI = EBendsBeatUI::Keep;

	// 空なら前の行のまま（例：Black、FPS、Vehicle、Cinematic）
	UPROPERTY(EditAnywhere, Category = "Beat")
	FName View;

	UPROPERTY(EditAnywhere, Category = "Beat")
	EBendsBeatInput Input = EBendsBeatInput::Keep;

	// 台詞の ID を | 区切りで明示するとき用。空なら、台詞のマスターの Beat 列から自動で集める
	UPROPERTY(EditAnywhere, Category = "Beat")
	FString Lines;

	UPROPERTY(EditAnywhere, Category = "Beat")
	float Duration = 0.f;

	UPROPERTY(EditAnywhere, Category = "Beat")
	EBendsBeatAdvance Advance = EBendsBeatAdvance::Time;

	UPROPERTY(EditAnywhere, Category = "Beat")
	FString Complete;

	UPROPERTY(EditAnywhere, Category = "Beat")
	bool Checkpoint = false;

	// チェックポイントから再開するときの地点の番号（そのセクションの中）。0 なら既定の地点
	UPROPERTY(EditAnywhere, Category = "Beat")
	int32 Point = 0;

	// | 区切り
	UPROPERTY(EditAnywhere, Category = "Beat")
	FString States;

	// | 区切り
	UPROPERTY(EditAnywhere, Category = "Beat")
	FString Actions;

	// 「フラグ 比較 値 : 行き先」を ; 区切り。* は既定の行き先
	UPROPERTY(EditAnywhere, Category = "Beat")
	FString Branch;

	UPROPERTY(EditAnywhere, Category = "Beat")
	FName Next;

	UPROPERTY(EditAnywhere, Category = "Beat")
	FString Note;

	// 行に入ったら、この時刻へ飛ぶ（"14:00:00"）。空なら飛ばない
	UPROPERTY(EditAnywhere, Category = "Beat|Clock")
	FString ClockSet;

	// この行からの時計の速さ（実時間 1 秒で何秒進むか）。0 なら前の行のまま
	UPROPERTY(EditAnywhere, Category = "Beat|Clock")
	float ClockScale = 0.f;

	// この時刻で止まって待つ（"14:20:00"）。空なら前の行のまま
	UPROPERTY(EditAnywhere, Category = "Beat|Clock")
	FString ClockHold;
};


/** 
* 分岐の 1 条件 
*/
struct FBendsBeatBranchCase
{
	FGameplayTag Flag;
	EBendsBranchOp Op = EBendsBranchOp::Default;
	int32 Value = 0;
	FName Target;
};

/** 
* 実行時の 1 行（タグに変換済み） 
*/
struct BENDSCORE_API FBendsBeat
{
	FName Name;
	int32 Order = 0;
	EBendsBeatType Type = EBendsBeatType::Event;

	// 無効なら前の行のまま
	FGameplayTag View; 
	EBendsBeatInput Input = EBendsBeatInput::Keep;
	FString Lines;

	EBendsBeatUI UI = EBendsBeatUI::Keep;

	float Duration = 0.f;
	EBendsBeatAdvance Advance = EBendsBeatAdvance::Time;
	FGameplayTag Complete;
	bool bCheckpoint = false;
	
	FBendsSectionId Section;
	int32 Point = 0;

	FGameplayTagContainer States;
	FGameplayTagContainer Actions;
	TArray<FBendsBeatBranchCase> Branches;
	FName Next;

	bool bHasClockSet = false;
	FBendsClockTime ClockSet;
	float ClockScale = 0.f;
	bool bHasClockHold = false;
	FBendsClockTime ClockHold;
};

