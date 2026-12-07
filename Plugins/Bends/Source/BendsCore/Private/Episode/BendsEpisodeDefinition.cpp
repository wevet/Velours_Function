// Copyright 2022 wevet works All Rights Reserved.

#include "Episode/BendsEpisodeDefinition.h"
#include "BendsCoreTags.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(BendsEpisodeDefinition)

const FBendsSectionDefinition* UBendsEpisodeDefinition::FindSection(const FBendsSectionId& Id) const
{
	if (Id.Kind == BendsCoreTags::TAG_Bends_Section_Start)
	{
		return &Start;
	}
	if (Id.Kind == BendsCoreTags::TAG_Bends_Section_End)
	{
		return &End;
	}
	if (Id.IsPhase())
	{
		const int32 Index = Id.Number - 1;
		return Phases.IsValidIndex(Index) ? &Phases[Index] : nullptr;
	}
	return nullptr;
}

FBendsSectionId UBendsEpisodeDefinition::GetNextSection(const FBendsSectionId& Id) const
{
	if (Id.Kind == BendsCoreTags::TAG_Bends_Section_Start)
	{
		return Phases.Num() > 0 ? FBendsSectionId::MakePhase(1) : FBendsSectionId::MakeEnd();
	}
	if (Id.IsPhase())
	{
		return Id.Number < Phases.Num() ? FBendsSectionId::MakePhase(Id.Number + 1) : FBendsSectionId::MakeEnd();
	}

	// There's nothing after gEndh
	return FBendsSectionId();
}

FPrimaryAssetId UBendsEpisodeDefinition::GetPrimaryAssetId() const
{
	return FPrimaryAssetId(TEXT("BendsEpisode"), GetFName());
}

