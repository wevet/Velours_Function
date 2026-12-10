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
	Choice,       // 選択肢を出す。Duration が制限時間（0 なら無制限）。時間切れは Next / Branch で進む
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
	Condition,		// Complete 列の条件（Done:SQ01、E1.X>=1）が満たされるまで待つ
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
* フラグの比較（分岐、選択肢の条件）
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
* フラグの書き方
*/
enum class EBendsFlagOp : uint8
{
	Set,		// Flag=値
	Add,		// Flag+=値
	Subtract,	// Flag-=値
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

	// 空なら前の行のまま（例：Black、FPS、ThirdPerson、Vehicle、Cinematic）
	UPROPERTY(EditAnywhere, Category = "Beat")
	FName View;

	UPROPERTY(EditAnywhere, Category = "Beat")
	EBendsBeatInput Input = EBendsBeatInput::Keep;

	// 台詞の ID を | 区切りで明示するとき用（別のエピソードの台詞も書ける）。
	// 空なら、台詞のマスターの Beat 列から自動で集める
	UPROPERTY(EditAnywhere, Category = "Beat")
	FString Lines;

	// この行で流す台詞に重ねる加工（Recording、Restored など。設定の LineLayers の名前）。空なら重ねない
	UPROPERTY(EditAnywhere, Category = "Beat")
	FName LineLayer;

	// Time のときの秒数。Choice のときは制限時間
	UPROPERTY(EditAnywhere, Category = "Beat")
	float Duration = 0.f;

	UPROPERTY(EditAnywhere, Category = "Beat")
	EBendsBeatAdvance Advance = EBendsBeatAdvance::Time;

	// 完了の条件。 & で全部、:対象 で対象を限る、 * 回数 で回数
	// 例：Reach、Pickup*4、Pickup:Pills&Pickup:Casing&Pickup:Phone
	// Advance が Condition のときは条件を書く（Done:SQ01、Done:SQ01|SQ02>=1、E1.X>=1）
	UPROPERTY(EditAnywhere, Category = "Beat")
	FString Complete;

	UPROPERTY(EditAnywhere, Category = "Beat")
	bool Checkpoint = false;

	// チェックポイントから再開するときの地点の番号（そのセクションの中）。0 なら既定の地点
	UPROPERTY(EditAnywhere, Category = "Beat")
	int32 Point = 0;

	// | 区切り。同じ親の下の新しいタグが、兄弟を置き換える（Radio.Jam.Low など）
	UPROPERTY(EditAnywhere, Category = "Beat")
	FString States;

	// | 区切り。引数は = で付ける（Mail.Receive|Notebook.Add=E3_N05|Video.Play=EL_Video01）
	UPROPERTY(EditAnywhere, Category = "Beat")
	FString Actions;

	// 行に入ったときに書くフラグ。; 区切り（E2.Doubt+=1;E1.TookEvidence=1）
	UPROPERTY(EditAnywhere, Category = "Beat|Flag")
	FString FlagsEnter;

	// 行が終わったときに書くフラグ。書き方は FlagsEnter と同じ
	UPROPERTY(EditAnywhere, Category = "Beat|Flag")
	FString FlagsExit;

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
* 条件の種類
*/
enum class EBendsConditionKind : uint8
{
	Flag,	// E2.Doubt>=2
	Done,	// Done:SQ01|SQ02>=1（完了したエピソードの数）
};

/**
* 条件（分岐、選択肢、Advance の Condition、サブの RequiredCondition）
*/
struct FBendsFlagCondition
{
	EBendsConditionKind Kind = EBendsConditionKind::Flag;
	FGameplayTag Flag;
	TArray<FGameplayTag> Episodes;	// Done のとき
	EBendsBranchOp Op = EBendsBranchOp::Default;
	int32 Value = 0;
};


/**
* 分岐の 1 条件
*/
struct FBendsBeatBranchCase
{
	FBendsFlagCondition Condition;
	FName Target;
};

/**
* フラグの書き込み（E2.Doubt+=1）
*/
struct FBendsFlagWrite
{
	FGameplayTag Flag;
	EBendsFlagOp Op = EBendsFlagOp::Set;
	int32 Value = 0;
};

/**
* アクション（Notebook.Add=E3_N05）
*/
struct FBendsBeatAction
{
	FGameplayTag Tag;
	FName Param;	// 引数。なければ None
};

/**
* 完了の条件の 1 項（Pickup:Pills*1）
*/
struct FBendsCompleteTerm
{
	FGameplayTag Tag;
	FName Target;		// 対象の名前。None なら対象を問わない
	int32 Count = 1;	// 必要な回数
};

/**
* 実行時の 1 行（タグに変換済み）
*/
struct BENDSCORE_API FBendsBeat
{
	FName Name;
	int32 Order = 0;
	EBendsBeatType Type = EBendsBeatType::Event;

	FBendsSectionId Section;
	int32 Point = 0;

	// 無効なら前の行のまま
	FGameplayTag View;
	EBendsBeatInput Input = EBendsBeatInput::Keep;
	EBendsBeatUI UI = EBendsBeatUI::Keep;

	FString Lines;
	FName LineLayer;

	float Duration = 0.f;
	EBendsBeatAdvance Advance = EBendsBeatAdvance::Time;
	TArray<FBendsCompleteTerm> Complete;	// すべて満たしたら完了
	// Advance が Condition のときの条件
	bool bHasWaitCondition = false;
	FBendsFlagCondition WaitCondition;

	bool bCheckpoint = false;

	FGameplayTagContainer States;
	TArray<FBendsBeatAction> Actions;
	TArray<FBendsFlagWrite> FlagsEnter;
	TArray<FBendsFlagWrite> FlagsExit;
	TArray<FBendsBeatBranchCase> Branches;
	FName Next;

	bool bHasClockSet = false;
	FBendsClockTime ClockSet;
	float ClockScale = 0.f;
	bool bHasClockHold = false;
	FBendsClockTime ClockHold;
};

