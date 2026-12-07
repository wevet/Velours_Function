// Copyright 2022 wevet works All Rights Reserved.

#include "Episode/BendsSectionId.h"
#include "BendsCoreTags.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(BendsSectionId)

bool FBendsSectionId::IsPhase() const
{
	return Kind == BendsCoreTags::TAG_Bends_Section_Phase;
}

FString FBendsSectionId::ToString() const
{
	if (Kind == BendsCoreTags::TAG_Bends_Section_Start)
	{
		return TEXT("Start");
	}
	if (Kind == BendsCoreTags::TAG_Bends_Section_End)
	{
		return TEXT("End");
	}
	if (IsPhase())
	{
		return FString::Printf(TEXT("Phase%d"), Number);
	}
	return TEXT("None");
}

bool FBendsSectionId::Parse(const FString& Text, FBendsSectionId& Out)
{
	const FString Trimmed = Text.TrimStartAndEnd();
	Out = FBendsSectionId();

	if (Trimmed.Equals(TEXT("Start"), ESearchCase::IgnoreCase))
	{
		Out.Kind = BendsCoreTags::TAG_Bends_Section_Start;
		return true;
	}
	if (Trimmed.Equals(TEXT("End"), ESearchCase::IgnoreCase))
	{
		Out.Kind = BendsCoreTags::TAG_Bends_Section_End;
		return true;
	}
	if (Trimmed.StartsWith(TEXT("Phase"), ESearchCase::IgnoreCase))
	{
		const FString Digits = Trimmed.RightChop(5);
		if (Digits.IsNumeric())
		{
			const int32 Number = FCString::Atoi(*Digits);
			if (Number >= 1)
			{
				Out.Kind = BendsCoreTags::TAG_Bends_Section_Phase;
				Out.Number = Number;
				return true;
			}
		}
	}
	return false;
}

FBendsSectionId FBendsSectionId::MakeStart()
{
	FBendsSectionId Id;
	Id.Kind = BendsCoreTags::TAG_Bends_Section_Start;
	return Id;
}

FBendsSectionId FBendsSectionId::MakePhase(int32 InNumber)
{
	FBendsSectionId Id;
	Id.Kind = BendsCoreTags::TAG_Bends_Section_Phase;
	Id.Number = FMath::Max(1, InNumber);
	return Id;
}

FBendsSectionId FBendsSectionId::MakeEnd()
{
	FBendsSectionId Id;
	Id.Kind = BendsCoreTags::TAG_Bends_Section_End;
	return Id;
}

