// Copyright 2022 wevet works All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Beat/BendsBeatTypes.h"
#include "BendsChoiceTypes.generated.h"

/**
* 選択肢を出す位置（BendsDialogue の EDialogueChoiceSlot と同じ並び）
*/
UENUM(BlueprintType)
enum class EBendsChoiceSlot : uint8
{
	Up,
	Down,
	Left,
	Right,
	Timeout,	// 画面に出さない。時間切れのときに選ばれる（Flags と Next を使う）
};

/**
 * 選択肢の表の 1 行。行名は <進行の行>_C<番号>（E2_050_C1）。
 * 表示文は String Table（キー = 行名）を優先し、なければ Text を出す。
 */
USTRUCT(BlueprintType)
struct BENDSCORE_API FBendsChoiceRow : public FTableRowBase
{
	GENERATED_BODY()

	// この選択肢を出す行（Type が Choice の行）
	UPROPERTY(EditAnywhere, Category = "Choice")
	FName Beat;

	UPROPERTY(EditAnywhere, Category = "Choice")
	EBendsChoiceSlot Slot = EBendsChoiceSlot::Up;

	// 表示文の原文（英語）
	UPROPERTY(EditAnywhere, Category = "Choice")
	FString Text;

	// 出す条件（E2.Doubt>=2）。空なら常に出す
	UPROPERTY(EditAnywhere, Category = "Choice")
	FString Condition;

	// 選んだときに書くフラグ。書き方は進行の表の FlagsEnter と同じ
	UPROPERTY(EditAnywhere, Category = "Choice")
	FString Flags;

	// 選んだあとに進む行。空なら選択肢の行の Next / Branch / Order で進む
	UPROPERTY(EditAnywhere, Category = "Choice")
	FName Next;

	UPROPERTY(EditAnywhere, Category = "Choice")
	FString Note;
};

/**
* 実行時の選択肢
*/
struct BENDSCORE_API FBendsChoice
{
	FName Name;
	FName Beat;
	EBendsChoiceSlot Slot = EBendsChoiceSlot::Up;
	FText Text;

	bool bHasCondition = false;
	FBendsFlagCondition Condition;

	TArray<FBendsFlagWrite> Flags;
	FName Next;
};

