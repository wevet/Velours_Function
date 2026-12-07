// Copyright 2022 wevet works All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Episode/BendsSectionId.h"
#include "Beat/BendsBeatTypes.h"

class UDataTable;
class UBendsProgressSubsystem;

/**
 * エピソードの行の一覧。DataTable から作り、Order の順に並べる。
 * 行の進め方（次の行、分岐）もここで決める。
 */
class BENDSCORE_API FBendsBeatScript
{
public:
	// EpisodeCode は PR、E1 など（ログに使う）
	bool Build(const UDataTable* Table, FName EpisodeCode);

	// セクションの最初の行
	const FBendsBeat* FindFirstBeatInSection(const FBendsSectionId& Section) const;

	// 表に出てくる順のセクションの一覧
	const TArray<FBendsSectionId>& GetSections() const { return Sections; }

	const TArray<FBendsBeat>& GetBeats() const { return Beats; }
	const FBendsBeat* FindBeat(FName Name) const;
	int32 FindIndex(FName Name) const { const int32* Found = IndexByName.Find(Name); return Found ? *Found : INDEX_NONE; }


	// 次の行（Branch、Next、Order の順で決める）。終わりなら NAME_None
	FName ResolveNext(const FBendsBeat& Current, const UBendsProgressSubsystem* Progress) const;

private:
	static FGameplayTag MakeTag(const FString& Prefix, const FString& Short);
	static void ParseTags(const FString& Prefix, const FString& Source, FGameplayTagContainer& Out);
	static bool ParseBranches(const FString& FlagPrefix, const FString& Source, TArray<FBendsBeatBranchCase>& Out);
	static bool EvaluateCase(const FBendsBeatBranchCase& Case, const UBendsProgressSubsystem* Progress);
	void Validate() const;

	TArray<FBendsBeat> Beats;
	TMap<FName, int32> IndexByName;
	TArray<FBendsSectionId> Sections;
};

