// Copyright 2022 wevet works All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Episode/BendsSectionId.h"
#include "Beat/BendsBeatTypes.h"
#include "Beat/BendsChoiceTypes.h"

class UDataTable;
class UStringTable;
class UBendsProgressSubsystem;

/**
 * A list of episode rows. Create it from a DataTable and sort it by the Order column.
 * This is also where you determine how to advance through the rows (next row, branching), as well as how to read and write options and flags.
 */
class BENDSCORE_API FBendsBeatScript
{
public:
	// EpisodeCode は PR、E1 など（ログに使う）
	bool Build(const UDataTable* Table, FName EpisodeCode);

	// 選択肢の表を読む。Build のあとに呼ぶ。表がなければ選択肢なしで true
	bool BuildChoices(const UDataTable* Table, const UStringTable* StringTable);

	// セクションの最初の行
	const FBendsBeat* FindFirstBeatInSection(const FBendsSectionId& Section) const;

	// 表に出てくる順のセクションの一覧
	const TArray<FBendsSectionId>& GetSections() const { return Sections; }

	const TArray<FBendsBeat>& GetBeats() const { return Beats; }
	const FBendsBeat* FindBeat(FName Name) const;
	int32 FindIndex(FName Name) const 
	{ 
		const int32* Found = IndexByName.Find(Name); 
		return Found ? *Found : INDEX_NONE; 
	}

	// 行の選択肢のうち、条件を満たすもの（Timeout は含まない）
	void GetChoices(FName BeatName, const UBendsProgressSubsystem* Progress, TArray<const FBendsChoice*>& OutChoices) const;

	// 時間切れの選択肢。なければ null（行の Branch / Next / Order で進む）
	const FBendsChoice* FindTimeoutChoice(FName BeatName) const;
	const FBendsChoice* FindChoice(FName ChoiceName) const;

	// 次の行（Branch、Next、Order の順で決める）。終わりなら NAME_None
	FName ResolveNext(const FBendsBeat& Current, const UBendsProgressSubsystem* Progress) const;

	// 条件を読む（E2.Doubt>=2、Done:SQ01、Done:SQ01|SQ02>=1）
	static bool ParseCondition(const FString& FlagPrefix, const FString& Source, FBendsFlagCondition& Out);
	static bool EvaluateCondition(const FBendsFlagCondition& Condition, const UBendsProgressSubsystem* Progress);
	static void ApplyFlags(const TArray<FBendsFlagWrite>& Writes, UBendsProgressSubsystem* Progress);

	static FGameplayTag MakeTag(const FString& Prefix, const FString& Short);

	static bool ParseFlagWrites(const FString& FlagPrefix, const FString& Source, TArray<FBendsFlagWrite>& Out);

private:
	static void ParseTags(const FString& Prefix, const FString& Source, FGameplayTagContainer& Out);
	static bool ParseBranches(const FString& FlagPrefix, const FString& Source, TArray<FBendsBeatBranchCase>& Out);

	static void ParseActions(const FString& Prefix, const FString& Source, TArray<FBendsBeatAction>& Out);
	static bool ParseComplete(const FString& Prefix, const FString& Source, TArray<FBendsCompleteTerm>& Out);

	void Validate() const;
	void ValidateChoices() const;

	TArray<FBendsBeat> Beats;
	TMap<FName, int32> IndexByName;
	TArray<FBendsSectionId> Sections;

	TArray<FBendsChoice> Choices;
	TMap<FName, TArray<int32>> ChoicesByBeat;
};

