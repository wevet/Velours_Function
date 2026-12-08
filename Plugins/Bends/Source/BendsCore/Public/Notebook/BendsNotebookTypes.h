// Copyright 2022 wevet works All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "BendsNotebookTypes.generated.h"

/**
* 手帳の項目の種類
*/
UENUM(BlueprintType)
enum class EBendsNotebookKind : uint8
{
	Entry,		// 記録（自動で書かれる一行）
	Evidence,	// 証拠
	Line,		// 証拠ボードの線（時刻の線など）。証拠は Group でこの線に属する
};

/**
 * One row in the notebook table. The row name is the item ID (E3_N05).
 * For text, prioritize the String Table (key = row name); if none is found, display the text.
 * To log an entry, write “Notebook.Add=<ID>” in the “Actions” column of the progress table.
 */
USTRUCT(BlueprintType)
struct BENDSCORE_API FBendsNotebookRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Notebook")
	EBendsNotebookKind Kind = EBendsNotebookKind::Entry;

	// 原文（英語）
	UPROPERTY(EditAnywhere, Category = "Notebook")
	FString Text;

	// 出所。空なら「出所なし」、Self なら自分で見た記録、それ以外は台詞の ID
	UPROPERTY(EditAnywhere, Category = "Notebook")
	FName Source;

	// Evidence のとき、属する線の ID（| 区切り。E3_L01|E3_L02）
	UPROPERTY(EditAnywhere, Category = "Notebook|Board")
	FString Group;

	UPROPERTY(EditAnywhere, Category = "Notebook")
	FString Note;
};

