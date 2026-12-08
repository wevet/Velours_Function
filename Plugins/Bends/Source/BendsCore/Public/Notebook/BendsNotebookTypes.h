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
	Link,		// 証拠ボードの線（From と To をつなぐ）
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

	// 出所の台詞の ID。空なら「出所なし」の一行
	UPROPERTY(EditAnywhere, Category = "Notebook")
	FName Source;

	// Link のとき、線でつなぐ 2 つの項目
	UPROPERTY(EditAnywhere, Category = "Notebook|Link")
	FName From;

	UPROPERTY(EditAnywhere, Category = "Notebook|Link")
	FName To;

	UPROPERTY(EditAnywhere, Category = "Notebook")
	FString Note;
};

