// Copyright 2022 wevet works All Rights Reserved.

#include "Beat/BendsBeatScript.h"
#include "BendsCore.h"
#include "BendsCoreSettings.h"
#include "BendsCoreTags.h"
#include "Progress/BendsProgressSubsystem.h"
#include "Engine/DataTable.h"

namespace BendsBeatScript
{
	FString Join(const FString& Prefix, const FString& Short)
	{
		return Prefix.IsEmpty() ? Short : (Prefix + TEXT(".") + Short);
	}
}

FGameplayTag FBendsBeatScript::MakeTag(const FString& Prefix, const FString& Short)
{
	const FString Trimmed = Short.TrimStartAndEnd();
	if (Trimmed.IsEmpty())
	{
		return FGameplayTag();
	}

	const FString Full = BendsBeatScript::Join(Prefix, Trimmed);
	const FGameplayTag Tag = FGameplayTag::RequestGameplayTag(FName(*Full), false);
	if (!Tag.IsValid())
	{
		UE_LOG(LogBends, Warning, TEXT("[BeatScript] Tag not found: %s"), *Full);
	}
	return Tag;
}

void FBendsBeatScript::ParseTags(const FString& Prefix, const FString& Source, FGameplayTagContainer& Out)
{
	TArray<FString> Parts;
	Source.ParseIntoArray(Parts, TEXT("|"), true);
	for (const FString& Part : Parts)
	{
		const FGameplayTag Tag = MakeTag(Prefix, Part);
		if (Tag.IsValid())
		{
			Out.AddTag(Tag);
		}
	}
}

bool FBendsBeatScript::ParseBranches(const FString& FlagPrefix, const FString& Source, TArray<FBendsBeatBranchCase>& Out)
{
	// 長い記号から先に調べる（>= を > と読まないように）
	static const TPair<const TCHAR*, EBendsBranchOp> Ops[] =
	{
		{ TEXT(">="), EBendsBranchOp::GreaterEqual },
		{ TEXT("<="), EBendsBranchOp::LessEqual },
		{ TEXT("=="), EBendsBranchOp::Equal },
		{ TEXT("!="), EBendsBranchOp::NotEqual },
		{ TEXT(">"),  EBendsBranchOp::Greater },
		{ TEXT("<"),  EBendsBranchOp::Less },
	};

	TArray<FString> Cases;
	Source.ParseIntoArray(Cases, TEXT(";"), true);

	for (const FString& RawCase : Cases)
	{
		FString Condition, Target;
		if (!RawCase.Split(TEXT(":"), &Condition, &Target))
		{
			UE_LOG(LogBends, Warning, TEXT("[BeatScript] Branch case has no target: %s"), *RawCase);
			return false;
		}

		Condition.TrimStartAndEndInline();
		FBendsBeatBranchCase& Case = Out.AddDefaulted_GetRef();
		Case.Target = FName(*Target.TrimStartAndEnd());

		if (Condition == TEXT("*"))
		{
			Case.Op = EBendsBranchOp::Default;
			continue;
		}

		bool bParsed = false;
		for (const TPair<const TCHAR*, EBendsBranchOp>& Op : Ops)
		{
			FString Left, Right;
			if (Condition.Split(Op.Key, &Left, &Right))
			{
				Case.Flag = MakeTag(FlagPrefix, Left);
				Case.Op = Op.Value;
				Case.Value = FCString::Atoi(*Right.TrimStartAndEnd());
				bParsed = Case.Flag.IsValid();
				break;
			}
		}

		if (!bParsed)
		{
			UE_LOG(LogBends, Warning, TEXT("[BeatScript] Invalid branch condition: %s"), *Condition);
			return false;
		}
	}
	return true;
}

bool FBendsBeatScript::Build(const UDataTable* Table, FName EpisodeCode)
{
	Beats.Reset();
	IndexByName.Reset();
	Sections.Reset();

	if (!Table || Table->GetRowStruct() != FBendsBeatRow::StaticStruct())
	{
		UE_LOG(LogBends, Error, TEXT("[BeatScript] %s is not a FBendsBeatRow table."), *GetNameSafe(Table));
		return false;
	}

	const UBendsCoreSettings* Settings = GetDefault<UBendsCoreSettings>();

	Table->ForeachRow<FBendsBeatRow>(TEXT("BendsBeatScript"), [&](const FName& RowName, const FBendsBeatRow& Row)
		{
			FBendsBeat& Beat = Beats.AddDefaulted_GetRef();
			Beat.Name = RowName;
			Beat.Order = Row.Order;

			if (!FBendsSectionId::Parse(Row.Section.ToString(), Beat.Section))
			{
				UE_LOG(LogBends, Error, TEXT("[BeatScript] %s: Invalid Section %s"), *RowName.ToString(), *Row.Section.ToString());
			}

			Beat.Type = Row.Type;
			Beat.View = Row.View.IsNone() ? FGameplayTag() : MakeTag(Settings->ViewTagPrefix, Row.View.ToString());
			Beat.Input = Row.Input;
			Beat.Lines = Row.Lines;
			Beat.Duration = Row.Duration;
			Beat.Advance = Row.Advance;
			Beat.bCheckpoint = Row.Checkpoint;
			Beat.Point = Row.Point;
			Beat.Next = Row.Next;
			Beat.UI = Row.UI;

			// 目標とトリガーは、タグの頭の部分が違う
			if (Row.Advance == EBendsBeatAdvance::Objective)
			{
				Beat.Complete = MakeTag(Settings->ObjectiveTagPrefix, Row.Complete);
			}
			else if (Row.Advance == EBendsBeatAdvance::Trigger)
			{
				Beat.Complete = MakeTag(Settings->TriggerTagPrefix, Row.Complete);
			}

			ParseTags(Settings->StateTagPrefix, Row.States, Beat.States);
			ParseTags(Settings->ActionTagPrefix, Row.Actions, Beat.Actions);

			if (Row.Type == EBendsBeatType::Branch)
			{
				ParseBranches(Settings->FlagTagPrefix, Row.Branch, Beat.Branches);
			}

			Beat.ClockScale = Row.ClockScale;

			if (!Row.ClockSet.IsEmpty())
			{
				Beat.bHasClockSet = FBendsClockTime::Parse(Row.ClockSet, Beat.ClockSet);
				if (!Beat.bHasClockSet)
				{
					UE_LOG(LogBends, Error, TEXT("[BeatScript] %s: Invalid ClockSet %s"), *RowName.ToString(), *Row.ClockSet);
				}
			}

			if (!Row.ClockHold.IsEmpty())
			{
				Beat.bHasClockHold = FBendsClockTime::Parse(Row.ClockHold, Beat.ClockHold);
				if (!Beat.bHasClockHold)
				{
					UE_LOG(LogBends, Error, TEXT("[BeatScript] %s: Invalid ClockHold %s"), *RowName.ToString(), *Row.ClockHold);
				}
			}
		});

	// Order の順に並べる（同じ Order なら行名の順）
	Beats.Sort([](const FBendsBeat& A, const FBendsBeat& B)
		{
			return A.Order != B.Order ? A.Order < B.Order : A.Name.LexicalLess(B.Name);
		});

	for (int32 Index = 0; Index < Beats.Num(); ++Index)
	{
		const FBendsBeat& Beat = Beats[Index];
		IndexByName.Add(Beat.Name, Index);

		// 表に出てくる順にセクションを集める（Start、Phase1、Phase2 ...、End）
		if (Beat.Section.IsValid())
		{
			Sections.AddUnique(Beat.Section);
		}
	}

	UE_LOG(LogBends, Log, TEXT("[BeatScript] %s: %d beats, %d sections."), *EpisodeCode.ToString(), Beats.Num(), Sections.Num());

	Validate();
	return Beats.Num() > 0;
}

void FBendsBeatScript::Validate() const
{

	if (Sections.Num() > 0)
	{
		if (Sections[0].Kind != BendsCoreTags::TAG_Bends_Section_Start)
		{
			UE_LOG(LogBends, Warning, TEXT("[BeatScript] The first section is %s, not Start."), *Sections[0].ToString());
		}
		if (Sections.Last().Kind != BendsCoreTags::TAG_Bends_Section_End)
		{
			UE_LOG(LogBends, Warning, TEXT("[BeatScript] The last section is %s, not End."), *Sections.Last().ToString());
		}

		int32 ExpectedPhase = 1;
		for (const FBendsSectionId& Section : Sections)
		{
			if (!Section.IsPhase())
			{
				continue;
			}
			if (Section.Number != ExpectedPhase)
			{
				UE_LOG(LogBends, Warning, TEXT("[BeatScript] %s appears where Phase%d is expected."), *Section.ToString(), ExpectedPhase);
			}
			ExpectedPhase = Section.Number + 1;
		}
	}

	for (const FBendsBeat& Beat : Beats)
	{
		if (!Beat.Section.IsValid())
		{
			UE_LOG(LogBends, Error, TEXT("[BeatScript] %s: No valid Section."), *Beat.Name.ToString());
		}

		if (!Beat.Next.IsNone() && !IndexByName.Contains(Beat.Next))
		{
			UE_LOG(LogBends, Error, TEXT("[BeatScript] %s: Next %s does not exist."), *Beat.Name.ToString(), *Beat.Next.ToString());
		}

		for (const FBendsBeatBranchCase& Case : Beat.Branches)
		{
			if (!IndexByName.Contains(Case.Target))
			{
				UE_LOG(LogBends, Error, TEXT("[BeatScript] %s: Branch target %s does not exist."), *Beat.Name.ToString(), *Case.Target.ToString());
			}
		}

		if (Beat.Type == EBendsBeatType::Branch && !Beat.Branches.ContainsByPredicate(
			[](const FBendsBeatBranchCase& Case) { return Case.Op == EBendsBranchOp::Default; }))
		{
			UE_LOG(LogBends, Warning, TEXT("[BeatScript] %s: Branch has no default (*)."), *Beat.Name.ToString());
		}

		if ((Beat.Advance == EBendsBeatAdvance::Objective || Beat.Advance == EBendsBeatAdvance::Trigger) && !Beat.Complete.IsValid())
		{
			UE_LOG(LogBends, Error, TEXT("[BeatScript] %s: Advance needs a valid Complete tag."), *Beat.Name.ToString());
		}

		if (Beat.Point < 0)
		{
			UE_LOG(LogBends, Warning, TEXT("[BeatScript] %s: Point %d is negative. Point 0 will be used."), *Beat.Name.ToString(), Beat.Point);
		}

		if (Beat.bHasClockSet && Beat.bHasClockHold && Beat.ClockHold.ToSeconds() < Beat.ClockSet.ToSeconds())
		{
			UE_LOG(LogBends, Warning, TEXT("[BeatScript] %s: ClockHold is earlier than ClockSet."), *Beat.Name.ToString());
		}
	}
}

const FBendsBeat* FBendsBeatScript::FindBeat(FName Name) const
{
	const int32 Index = FindIndex(Name);
	return Beats.IsValidIndex(Index) ? &Beats[Index] : nullptr;
}

const FBendsBeat* FBendsBeatScript::FindFirstBeatInSection(const FBendsSectionId& Section) const
{
	return Beats.FindByPredicate([&Section](const FBendsBeat& Beat) { return Beat.Section == Section; });
}

bool FBendsBeatScript::EvaluateCase(const FBendsBeatBranchCase& Case, const UBendsProgressSubsystem* Progress)
{
	if (Case.Op == EBendsBranchOp::Default)
	{
		return true;
	}

	const int32 Value = Progress ? Progress->GetFlag(Case.Flag) : 0;
	switch (Case.Op)
	{
	case EBendsBranchOp::Equal:
		return Value == Case.Value;
	case EBendsBranchOp::NotEqual:
		return Value != Case.Value;
	case EBendsBranchOp::Greater:
		return Value > Case.Value;
	case EBendsBranchOp::GreaterEqual:
		return Value >= Case.Value;
	case EBendsBranchOp::Less:
		return Value < Case.Value;
	case EBendsBranchOp::LessEqual:
		return Value <= Case.Value;
	default:              
		return false;
	}
}

FName FBendsBeatScript::ResolveNext(const FBendsBeat& Current, const UBendsProgressSubsystem* Progress) const
{
	// 1. 分岐
	for (const FBendsBeatBranchCase& Case : Current.Branches)
	{
		if (EvaluateCase(Case, Progress))
		{
			return Case.Target;
		}
	}

	// 2. 行き先の指定
	if (!Current.Next.IsNone())
	{
		return Current.Next;
	}

	// 3. Order の順で次の行
	const int32 Index = FindIndex(Current.Name);
	return Beats.IsValidIndex(Index + 1) ? Beats[Index + 1].Name : NAME_None;
}

