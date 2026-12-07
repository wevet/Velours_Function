// Copyright 2022 wevet works All Rights Reserved.

#include "Episode/BendsEpisodeDefinition.h"
#include "BendsCoreTags.h"
#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

#include UE_INLINE_GENERATED_CPP_BY_NAME(BendsEpisodeDefinition)

FBendsSectionId UBendsEpisodeDefinition::GetSectionId(int32 Index) const
{
	FBendsSectionId Id;
	if (!Sections.IsValidIndex(Index))
	{
		return Id;
	}

	Id.Kind = Sections[Index].Kind;
	if (Id.IsPhase())
	{
		for (int32 i = 0; i <= Index; ++i)
		{
			if (Sections[i].Kind == BendsCoreTags::TAG_Bends_Section_Phase)
			{
				++Id.Number;
			}
		}
	}
	return Id;
}

int32 UBendsEpisodeDefinition::FindSectionIndex(const FBendsSectionId& Id) const
{
	int32 PhaseCount = 0;
	for (int32 i = 0; i < Sections.Num(); ++i)
	{
		const FGameplayTag& Kind = Sections[i].Kind;
		if (Kind == BendsCoreTags::TAG_Bends_Section_Phase)
		{
			++PhaseCount;
		}

		if (Kind == Id.Kind && (!Id.IsPhase() || PhaseCount == Id.Number))
		{
			return i;
		}
	}
	return INDEX_NONE;
}

const FBendsSectionDefinition* UBendsEpisodeDefinition::FindSection(const FBendsSectionId& Id) const
{
	const int32 Index = FindSectionIndex(Id);
	return Sections.IsValidIndex(Index) ? &Sections[Index] : nullptr;
}

#if WITH_EDITOR
EDataValidationResult UBendsEpisodeDefinition::IsDataValid(FDataValidationContext& Context) const
{
	EDataValidationResult Result = Super::IsDataValid(Context);

	if (Sections.Num() < 2
		|| Sections[0].Kind != BendsCoreTags::TAG_Bends_Section_Start
		|| Sections.Last().Kind != BendsCoreTags::TAG_Bends_Section_End)
	{
		Context.AddError(FText::FromString(TEXT("Sections must begin with Start and end with End.")));
		Result = EDataValidationResult::Invalid;
	}

	for (int32 i = 1; i < Sections.Num() - 1; ++i)
	{
		if (Sections[i].Kind != BendsCoreTags::TAG_Bends_Section_Phase)
		{
			Context.AddError(FText::FromString(FString::Printf(TEXT("Sections[%d] must be Phase."), i)));
			Result = EDataValidationResult::Invalid;
		}
	}
	return Result;
}
#endif

FPrimaryAssetId UBendsEpisodeDefinition::GetPrimaryAssetId() const
{
	return FPrimaryAssetId(TEXT("BendsEpisode"), GetFName());
}

