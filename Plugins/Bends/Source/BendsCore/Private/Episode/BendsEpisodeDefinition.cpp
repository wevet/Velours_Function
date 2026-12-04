// Copyright 2022 wevet works All Rights Reserved.

#include "Episode/BendsEpisodeDefinition.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(BendsEpisodeDefinition)

const FBendsSectionDefinition* UBendsEpisodeDefinition::FindSection(const FGameplayTag& Section) const
{
	return Sections.FindByPredicate([&Section](const FBendsSectionDefinition& Def) { return Def.Section == Section; });
}

FPrimaryAssetId UBendsEpisodeDefinition::GetPrimaryAssetId() const
{
	return FPrimaryAssetId(TEXT("BendsEpisode"), GetFName());
}

