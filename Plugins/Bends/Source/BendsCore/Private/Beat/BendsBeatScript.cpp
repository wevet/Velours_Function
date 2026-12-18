// Copyright 2022 wevet works All Rights Reserved.

#include "Beat/BendsBeatScript.h"
#include "BendsCore.h"
#include "BendsCoreSettings.h"
#include "BendsCoreTags.h"
#include "Progress/BendsProgressSubsystem.h"
#include "Episode/BendsEpisodeDefinition.h"

#include "Engine/DataTable.h"
#include "Internationalization/StringTable.h"
#include "Internationalization/StringTableCore.h"


namespace BendsBeatScript
{
	FString Join(const FString& Prefix, const FString& Short)
	{
		return Prefix.IsEmpty() ? Short : (Prefix + TEXT(".") + Short);
	}

	// String Table にキーがあればそれを、なければ原文を返す
	FText MakeText(const UStringTable* StringTable, FName Key, const FString& Source)
	{
		if (StringTable)
		{
			const FString KeyString = Key.ToString();
			if (StringTable->GetStringTable()->FindEntry(FTextKey(KeyString)).IsValid())
			{
				return FText::FromStringTable(StringTable->GetStringTableId(), KeyString);
			}
			UE_LOG(LogBends, Warning, TEXT("[BeatScript] %s is not in the string table."), *KeyString);
		}
		return FText::FromString(Source);
	}
}


#pragma region Parse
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

bool FBendsBeatScript::ParseCondition(const FString& FlagPrefix, const FString& Source, FBendsFlagCondition& Out)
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

	Out = FBendsFlagCondition();
	FString Condition = Source.TrimStartAndEnd();

	// Done:SQ01|SQ02>=1（完了したエピソードの数）
	const bool bDone = Condition.StartsWith(TEXT("Done:"), ESearchCase::IgnoreCase);
	if (bDone)
	{
		Out.Kind = EBendsConditionKind::Done;
		Condition.RightChopInline(5);
	}

	FString Left = Condition;
	bool bHasOp = false;
	for (const TPair<const TCHAR*, EBendsBranchOp>& Op : Ops)
	{
		FString OpLeft, OpRight;
		if (Condition.Split(Op.Key, &OpLeft, &OpRight))
		{
			Left = OpLeft;
			Out.Op = Op.Value;
			Out.Value = FCString::Atoi(*OpRight.TrimStartAndEnd());
			bHasOp = true;
			break;
		}
	}

	if (bDone)
	{
		TArray<FString> Codes;
		Left.ParseIntoArray(Codes, TEXT("|"), true);
		for (const FString& Code : Codes)
		{
			const UBendsEpisodeDefinition* Definition = UBendsCoreSettings::FindEpisodeByCode(FName(*Code.TrimStartAndEnd()));
			if (!Definition || !Definition->Episode.IsValid())
			{
				UE_LOG(LogBends, Warning, TEXT("[BeatScript] Episode %s is not in the settings: %s"), *Code, *Source);
				return false;
			}
			Out.Episodes.Add(Definition->Episode);
		}

		// 比較を書かなければ、全部が完了していること
		if (!bHasOp)
		{
			Out.Op = EBendsBranchOp::GreaterEqual;
			Out.Value = Out.Episodes.Num();
		}
		return Out.Episodes.Num() > 0;
	}

	if (!bHasOp)
	{
		UE_LOG(LogBends, Warning, TEXT("[BeatScript] Invalid condition: %s"), *Source);
		return false;
	}

	Out.Flag = MakeTag(FlagPrefix, Left);
	return Out.Flag.IsValid();
}



bool FBendsBeatScript::ParseBranches(const FString& FlagPrefix, const FString& Source, TArray<FBendsBeatBranchCase>& Out)
{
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

		FBendsBeatBranchCase& Case = Out.AddDefaulted_GetRef();
		Case.Target = FName(*Target.TrimStartAndEnd());

		if (Condition.TrimStartAndEnd() == TEXT("*"))
		{
			Case.Condition.Op = EBendsBranchOp::Default;
			continue;
		}

		if (!ParseCondition(FlagPrefix, Condition, Case.Condition))
		{
			return false;
		}
	}
	return true;
}

bool FBendsBeatScript::ParseFlagWrites(const FString& FlagPrefix, const FString& Source, TArray<FBendsFlagWrite>& Out)
{
	bool bAllParsed = true;

	TArray<FString> Parts;
	Source.ParseIntoArray(Parts, TEXT(";"), true);
	for (FString Part : Parts)
	{
		Part.TrimStartAndEndInline();
		if (Part.IsEmpty())
		{
			continue;
		}

		FBendsFlagWrite Write;
		FString Left, Right;

		// += と -= を = より先に調べる
		if (Part.Split(TEXT("+="), &Left, &Right))
		{
			Write.Op = EBendsFlagOp::Add;
		}
		else if (Part.Split(TEXT("-="), &Left, &Right))
		{
			Write.Op = EBendsFlagOp::Subtract;
		}
		else if (Part.Split(TEXT("="), &Left, &Right))
		{
			Write.Op = EBendsFlagOp::Set;
		}
		else
		{
			// 値を書かなければ 1 を入れる（E1.TookEvidence → E1.TookEvidence=1）
			Left = Part;
			Right = TEXT("1");
			Write.Op = EBendsFlagOp::Set;
		}

		Right.TrimStartAndEndInline();
		if (!Right.IsNumeric())
		{
			UE_LOG(LogBends, Warning, TEXT("[BeatScript] Invalid flag value: %s"), *Part);
			bAllParsed = false;
			continue;
		}

		Write.Flag = MakeTag(FlagPrefix, Left);
		Write.Value = FCString::Atoi(*Right);
		if (Write.Flag.IsValid())
		{
			Out.Add(Write);
		}
		else
		{
			bAllParsed = false;
		}
	}
	return bAllParsed;
}

void FBendsBeatScript::ParseActions(const FString& Prefix, const FString& Source, TArray<FBendsBeatAction>& Out)
{
	TArray<FString> Parts;
	Source.ParseIntoArray(Parts, TEXT("|"), true);
	for (const FString& Part : Parts)
	{
		FString Name = Part;
		FString Param;
		Part.Split(TEXT("="), &Name, &Param);

		FBendsBeatAction Action;
		Action.Tag = MakeTag(Prefix, Name);
		Param.TrimStartAndEndInline();
		Action.Param = Param.IsEmpty() ? NAME_None : FName(*Param);

		if (Action.Tag.IsValid())
		{
			Out.Add(Action);
		}
	}
}

bool FBendsBeatScript::ParseComplete(const FString& Prefix, const FString& Source, TArray<FBendsCompleteTerm>& Out)
{
	TArray<FString> Terms;
	Source.ParseIntoArray(Terms, TEXT("&"), true);

	for (const FString& RawTerm : Terms)
	{
		FString Body = RawTerm.TrimStartAndEnd();
		FBendsCompleteTerm Term;

		// 回数（*4）
		FString Left, Right;
		if (Body.Split(TEXT("*"), &Left, &Right, ESearchCase::CaseSensitive, ESearchDir::FromEnd))
		{
			Right.TrimStartAndEndInline();
			if (!Right.IsNumeric() || FCString::Atoi(*Right) < 1)
			{
				UE_LOG(LogBends, Warning, TEXT("[BeatScript] Invalid count: %s"), *RawTerm);
				return false;
			}
			Term.Count = FCString::Atoi(*Right);
			Body = Left;
		}

		// 対象（:Pills）
		FString TagText = Body;
		FString Target;
		Body.Split(TEXT(":"), &TagText, &Target);

		Term.Tag = MakeTag(Prefix, TagText);
		Target.TrimStartAndEndInline();
		Term.Target = Target.IsEmpty() ? NAME_None : FName(*Target);

		if (!Term.Tag.IsValid())
		{
			return false;
		}
		Out.Add(Term);
	}
	return Out.Num() > 0;
}
#pragma endregion


#pragma region Build
bool FBendsBeatScript::Build(const UDataTable* Table, FName EpisodeCode)
{
	Beats.Reset();
	IndexByName.Reset();
	Sections.Reset();
	Choices.Reset();
	ChoicesByBeat.Reset();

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

			if (Row.Point < 0)
			{
				UE_LOG(LogBends, Warning, TEXT("[BeatScript] %s: Point %d is negative. Point 0 will be used."), *RowName.ToString(), Row.Point);
			}
			Beat.Point = FMath::Max(0, Row.Point);

			Beat.Type = Row.Type;
			Beat.View = (Row.View.IsNone() || Row.View == TEXT("Keep")) 
				? FGameplayTag()
				: MakeTag(Settings->ViewTagPrefix, Row.View.ToString());

			Beat.Input = Row.Input;
			Beat.UI = Row.UI;
			Beat.Lines = Row.Lines;
			Beat.LineLayer = Row.LineLayer;
			Beat.Duration = Row.Duration;
			Beat.Advance = Row.Advance;
			Beat.bCheckpoint = Row.Checkpoint;
			Beat.Next = Row.Next;

			// 目標とトリガーは、タグの頭の部分が違う
			if (Row.Advance == EBendsBeatAdvance::Objective || Row.Advance == EBendsBeatAdvance::Trigger)
			{
				const FString& Prefix = (Row.Advance == EBendsBeatAdvance::Objective) ? Settings->ObjectiveTagPrefix : Settings->TriggerTagPrefix;
				if (!ParseComplete(Prefix, Row.Complete, Beat.Complete))
				{
					UE_LOG(LogBends, Error, TEXT("[BeatScript] %s: Invalid Complete %s"), *RowName.ToString(), *Row.Complete);
				}
			}

			if (Row.Advance == EBendsBeatAdvance::Condition)
			{
				Beat.bHasWaitCondition = ParseCondition(Settings->FlagTagPrefix, Row.Complete, Beat.WaitCondition);
				if (!Beat.bHasWaitCondition)
				{
					UE_LOG(LogBends, Error, TEXT("[BeatScript] %s: Invalid Condition %s"), *RowName.ToString(), *Row.Complete);
				}
			}

			ParseTags(Settings->StateTagPrefix, Row.States, Beat.States);
			ParseActions(Settings->ActionTagPrefix, Row.Actions, Beat.Actions);

			if (!ParseFlagWrites(Settings->FlagTagPrefix, Row.FlagsEnter, Beat.FlagsEnter))
			{
				UE_LOG(LogBends, Error, TEXT("[BeatScript] %s: Invalid FlagsEnter %s"), *RowName.ToString(), *Row.FlagsEnter);
			}
			if (!ParseFlagWrites(Settings->FlagTagPrefix, Row.FlagsExit, Beat.FlagsExit))
			{
				UE_LOG(LogBends, Error, TEXT("[BeatScript] %s: Invalid FlagsExit %s"), *RowName.ToString(), *Row.FlagsExit);
			}

			// 分岐は Branch の行に限らず書ける（Choice の時間切れの行き先にも使う）
			if (!Row.Branch.IsEmpty())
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

bool FBendsBeatScript::BuildChoices(const UDataTable* Table, const UStringTable* StringTable)
{
	Choices.Reset();
	ChoicesByBeat.Reset();

	if (!Table)
	{
		ValidateChoices();
		return true;
	}

	if (Table->GetRowStruct() != FBendsChoiceRow::StaticStruct())
	{
		UE_LOG(LogBends, Error, TEXT("[BeatScript] %s is not a FBendsChoiceRow table."), *GetNameSafe(Table));
		return false;
	}

	const UBendsCoreSettings* Settings = GetDefault<UBendsCoreSettings>();

	Table->ForeachRow<FBendsChoiceRow>(TEXT("BendsChoices"), [&](const FName& RowName, const FBendsChoiceRow& Row)
		{
			FBendsChoice& Choice = Choices.AddDefaulted_GetRef();
			Choice.Name = RowName;
			Choice.Beat = Row.Beat;
			Choice.Slot = Row.Slot;
			Choice.Next = Row.Next;
			Choice.Text = BendsBeatScript::MakeText(StringTable, RowName, Row.Text);

			if (!Row.Condition.TrimStartAndEnd().IsEmpty())
			{
				Choice.bHasCondition = true;
				if (!ParseCondition(Settings->FlagTagPrefix, Row.Condition, Choice.Condition))
				{
					UE_LOG(LogBends, Error, TEXT("[BeatScript] %s: Invalid Condition %s"), *RowName.ToString(), *Row.Condition);
				}
			}

			if (!ParseFlagWrites(Settings->FlagTagPrefix, Row.Flags, Choice.Flags))
			{
				UE_LOG(LogBends, Error, TEXT("[BeatScript] %s: Invalid Flags %s"), *RowName.ToString(), *Row.Flags);
			}
		});

	// 行名の順に並べる（C1、C2 ...）
	Choices.Sort([](const FBendsChoice& A, const FBendsChoice& B) { return A.Name.LexicalLess(B.Name); });

	for (int32 Index = 0; Index < Choices.Num(); ++Index)
	{
		ChoicesByBeat.FindOrAdd(Choices[Index].Beat).Add(Index);
	}

	UE_LOG(LogBends, Log, TEXT("[BeatScript] %d choices."), Choices.Num());

	ValidateChoices();
	return true;
}
#pragma endregion


#pragma region Validate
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
		const FString Name = Beat.Name.ToString();

		if (!Beat.Section.IsValid())
		{
			UE_LOG(LogBends, Error, TEXT("[BeatScript] %s: No valid Section."), *Name);
		}

		if (!Beat.Next.IsNone() && !IndexByName.Contains(Beat.Next))
		{
			UE_LOG(LogBends, Error, TEXT("[BeatScript] %s: Next %s does not exist."), *Name, *Beat.Next.ToString());
		}

		for (const FBendsBeatBranchCase& Case : Beat.Branches)
		{
			if (!IndexByName.Contains(Case.Target))
			{
				UE_LOG(LogBends, Error, TEXT("[BeatScript] %s: Branch target %s does not exist."), *Name, *Case.Target.ToString());
			}
		}

		if (Beat.Type == EBendsBeatType::Branch && !Beat.Branches.ContainsByPredicate(
			[](const FBendsBeatBranchCase& Case) { return Case.Condition.Op == EBendsBranchOp::Default; }))
		{
			UE_LOG(LogBends, Warning, TEXT("[BeatScript] %s: Branch has no default (*)."), *Name);
		}

		if ((Beat.Advance == EBendsBeatAdvance::Objective || Beat.Advance == EBendsBeatAdvance::Trigger) && Beat.Complete.Num() == 0)
		{
			UE_LOG(LogBends, Error, TEXT("[BeatScript] %s: Advance needs a valid Complete."), *Name);
		}

		if (Beat.bHasClockSet && Beat.bHasClockHold && Beat.ClockHold.ToSeconds() < Beat.ClockSet.ToSeconds())
		{
			UE_LOG(LogBends, Warning, TEXT("[BeatScript] %s: ClockHold is earlier than ClockSet."), *Name);
		}

		if (Beat.Advance == EBendsBeatAdvance::Condition && !Beat.bHasWaitCondition)
		{
			UE_LOG(LogBends, Error, TEXT("[BeatScript] %s: Advance Condition needs a valid condition in Complete."), *Name);
		}
	}
}

void FBendsBeatScript::ValidateChoices() const
{
	for (const FBendsChoice& Choice : Choices)
	{
		const FString Name = Choice.Name.ToString();
		const FBendsBeat* Beat = FindBeat(Choice.Beat);

		if (!Beat)
		{
			UE_LOG(LogBends, Error, TEXT("[BeatScript] %s: Beat %s does not exist."), *Name, *Choice.Beat.ToString());
		}
		else if (Beat->Type != EBendsBeatType::Choice)
		{
			UE_LOG(LogBends, Warning, TEXT("[BeatScript] %s: Beat %s is not a Choice beat."), *Name, *Choice.Beat.ToString());
		}

		if (!Choice.Next.IsNone() && !IndexByName.Contains(Choice.Next))
		{
			UE_LOG(LogBends, Error, TEXT("[BeatScript] %s: Next %s does not exist."), *Name, *Choice.Next.ToString());
		}
	}

	// 同じ行で位置が重なっていないか
	for (const TPair<FName, TArray<int32>>& Pair : ChoicesByBeat)
	{
		TSet<EBendsChoiceSlot> Used;
		for (const int32 Index : Pair.Value)
		{
			bool bAlready = false;
			Used.Add(Choices[Index].Slot, &bAlready);
			if (bAlready)
			{
				UE_LOG(LogBends, Warning, TEXT("[BeatScript] %s: Slot is used twice in %s."), *Choices[Index].Name.ToString(), *Pair.Key.ToString());
			}
		}
	}

	// Choice の行に選択肢があるか
	for (const FBendsBeat& Beat : Beats)
	{
		if (Beat.Type != EBendsBeatType::Choice)
		{
			continue;
		}

		if (!ChoicesByBeat.Contains(Beat.Name))
		{
			UE_LOG(LogBends, Error, TEXT("[BeatScript] %s: Choice beat has no choices."), *Beat.Name.ToString());
		}

		if (FindTimeoutChoice(Beat.Name) && Beat.Duration <= 0.f)
		{
			UE_LOG(LogBends, Warning, TEXT("[BeatScript] %s: Has a Timeout choice but Duration is 0 (no time limit)."), *Beat.Name.ToString());
		}
	}
}
#pragma endregion


#pragma region Query
const FBendsBeat* FBendsBeatScript::FindBeat(FName Name) const
{
	const int32 Index = FindIndex(Name);
	return Beats.IsValidIndex(Index) ? &Beats[Index] : nullptr;
}

const FBendsBeat* FBendsBeatScript::FindFirstBeatInSection(const FBendsSectionId& Section) const
{
	return Beats.FindByPredicate([&Section](const FBendsBeat& Beat) { return Beat.Section == Section; });
}

void FBendsBeatScript::GetChoices(FName BeatName, const UBendsProgressSubsystem* Progress, TArray<const FBendsChoice*>& OutChoices) const
{
	if (const TArray<int32>* Indices = ChoicesByBeat.Find(BeatName))
	{
		for (const int32 Index : *Indices)
		{
			const FBendsChoice& Choice = Choices[Index];
			if (Choice.Slot == EBendsChoiceSlot::Timeout)
			{
				continue;
			}
			if (!Choice.bHasCondition || EvaluateCondition(Choice.Condition, Progress))
			{
				OutChoices.Add(&Choice);
			}
		}
	}
}

const FBendsChoice* FBendsBeatScript::FindTimeoutChoice(FName BeatName) const
{
	if (const TArray<int32>* Indices = ChoicesByBeat.Find(BeatName))
	{
		for (const int32 Index : *Indices)
		{
			if (Choices[Index].Slot == EBendsChoiceSlot::Timeout)
			{
				return &Choices[Index];
			}
		}
	}
	return nullptr;
}

const FBendsChoice* FBendsBeatScript::FindChoice(FName ChoiceName) const
{
	return Choices.FindByPredicate([ChoiceName](const FBendsChoice& Choice) { return Choice.Name == ChoiceName; });
}

bool FBendsBeatScript::EvaluateCondition(const FBendsFlagCondition& Condition, const UBendsProgressSubsystem* Progress)
{
	if (Condition.Op == EBendsBranchOp::Default)
	{
		return true;
	}

	int32 Value = 0;
	if (Condition.Kind == EBendsConditionKind::Done)
	{
		for (const FGameplayTag& Episode : Condition.Episodes)
		{
			if (Progress && Progress->IsEpisodeCompleted(Episode))
			{
				++Value;
			}
		}
	}
	else
	{
		Value = Progress ? Progress->GetFlag(Condition.Flag) : 0;
	}

	switch (Condition.Op)
	{
	case EBendsBranchOp::Equal:
		return Value == Condition.Value;
	case EBendsBranchOp::NotEqual:
		return Value != Condition.Value;
	case EBendsBranchOp::Greater:
		return Value > Condition.Value;
	case EBendsBranchOp::GreaterEqual:
		return Value >= Condition.Value;
	case EBendsBranchOp::Less:
		return Value < Condition.Value;
	case EBendsBranchOp::LessEqual:	
		return Value <= Condition.Value;
	default:	
		return false;
	}
}

void FBendsBeatScript::ApplyFlags(const TArray<FBendsFlagWrite>& Writes, UBendsProgressSubsystem* Progress)
{
	if (!Progress)
	{
		return;
	}

	for (const FBendsFlagWrite& Write : Writes)
	{
		switch (Write.Op)
		{
		case EBendsFlagOp::Set:	
			Progress->SetFlag(Write.Flag, Write.Value); break;
		case EBendsFlagOp::Add:	
			Progress->AddFlag(Write.Flag, Write.Value); break;
		case EBendsFlagOp::Subtract:
			Progress->AddFlag(Write.Flag, -Write.Value); break;
		}
	}
}

FName FBendsBeatScript::ResolveNext(const FBendsBeat& Current, const UBendsProgressSubsystem* Progress) const
{
	// 1. 分岐
	for (const FBendsBeatBranchCase& Case : Current.Branches)
	{
		if (EvaluateCondition(Case.Condition, Progress))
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
#pragma endregion

