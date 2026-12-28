// Copyright 2022 wevet works All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

class UDataTable;
class UStringTable;
class UPackage;
class UScriptStruct;
class UBendsEpisodeDefinition;

struct FBendsImportResult
{
	int32 Episodes = 0;
	int32 Errors = 0;
	int32 Warnings = 0;
};

/**
 * エピソードの CSV から、DataTable、String Table、エピソードの定義を作る。
 * - CSV：<プロジェクト>/<Part>/Data/Episodes/<Code>/Beats_<Code>.csv（Lines、Choices、Notebook も同じ）
 * - アセット：/Game/Bends/<Part>/Episodes/<Code>/DT_Beats_<Code> など
 * - パート（Pt1、Pt2）とエピソード（PR、E1）は、置いてあるフォルダから探す
 * - CSV は UTF-8（BOM 付き）
 */
class BENDSEDITOR_API FBendsEpisodeImporter
{
public:
	static const FName LogName;

	// <プロジェクト>/Pt*/Data/Episodes があるパート
	static TArray<FString> FindParts();

	// パートのエピソード（Beats_<Code>.csv があるフォルダ）
	static TArray<FName> FindEpisodes(const FString& Part);

	static FBendsImportResult ImportAll();
	static FBendsImportResult ImportPart(const FString& Part);
	static FBendsImportResult ImportEpisodes(const FString& Part, const TArray<FName>& Codes);

private:
	static void BeginImport(const FString& Title);

	static bool ImportEpisode(const FString& Part, FName Code, FBendsImportResult& Result);

	static UDataTable* ImportTable(const FString& CsvFile, const FString& AssetPath, const FString& AssetName,
		UScriptStruct* RowStruct, bool bRequired, TArray<UPackage*>& OutPackages, FBendsImportResult& Result);

	static void AssignLineAssets(UDataTable* Lines, FName Code, FBendsImportResult& Result);

	static UStringTable* BuildStringTable(const FString& AssetPath, const FString& AssetName,
		const UDataTable* Lines, const UDataTable* Choices, const UDataTable* Notebook,
		TArray<UPackage*>& OutPackages, FBendsImportResult& Result);

	static void Validate(const UBendsEpisodeDefinition* Definition, const UDataTable* Beats, const UDataTable* Lines,
		const UDataTable* Choices, const UDataTable* Environment, const UStringTable* Strings, FBendsImportResult& Result);

	static FString GetSourceDir(const FString& Part);
	static FString GetAssetRoot(const FString& Part);

	static void Report(int32 Severity, const FString& Message, FBendsImportResult& Result);
	static void Finish(const FBendsImportResult& Result);

	static void ApplyEpisodeSettings(const FString& CsvFile, UBendsEpisodeDefinition* Definition, FName Code, FBendsImportResult& Result);
};

