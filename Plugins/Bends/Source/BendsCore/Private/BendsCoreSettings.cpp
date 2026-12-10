// Copyright 2022 wevet works All Rights Reserved.

#include "BendsCoreSettings.h"
#include "Episode/BendsEpisodeDefinition.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(BendsCoreSettings)

namespace BendsCoreSettings
{
	template <typename PredicateType>
	const UBendsEpisodeDefinition* FindIn(const TArray<TSoftObjectPtr<UBendsEpisodeDefinition>>& List, PredicateType Predicate)
	{
		for (const TSoftObjectPtr<UBendsEpisodeDefinition>& Soft : List)
		{
			// 定義は小さいので同期で読む
			const UBendsEpisodeDefinition* Definition = Soft.LoadSynchronous();
			if (Definition && Predicate(*Definition))
			{
				return Definition;
			}
		}
		return nullptr;
	}
}

const UBendsEpisodeDefinition* UBendsCoreSettings::FindEpisode(const FGameplayTag& Episode)
{
	if (!Episode.IsValid())
	{
		return nullptr;
	}

	const UBendsCoreSettings* Settings = GetDefault<UBendsCoreSettings>();
	auto Match = [&Episode](const UBendsEpisodeDefinition& Definition) { return Definition.Episode == Episode; };

	if (const UBendsEpisodeDefinition* Found = BendsCoreSettings::FindIn(Settings->Episodes, Match))
	{
		return Found;
	}
	return BendsCoreSettings::FindIn(Settings->SubEpisodes, Match);
}

const UBendsEpisodeDefinition* UBendsCoreSettings::FindEpisodeByCode(FName Code)
{
	if (Code.IsNone())
	{
		return nullptr;
	}

	const UBendsCoreSettings* Settings = GetDefault<UBendsCoreSettings>();
	auto Match = [Code](const UBendsEpisodeDefinition& Definition) { return Definition.BeatCode == Code; };

	if (const UBendsEpisodeDefinition* Found = BendsCoreSettings::FindIn(Settings->Episodes, Match))
	{
		return Found;
	}
	return BendsCoreSettings::FindIn(Settings->SubEpisodes, Match);
}

const UBendsEpisodeDefinition* UBendsCoreSettings::FindNextEpisode(const FGameplayTag& Episode)
{
	const TArray<TSoftObjectPtr<UBendsEpisodeDefinition>>& List = GetDefault<UBendsCoreSettings>()->Episodes;
	for (int32 Index = 0; Index < List.Num(); ++Index)
	{
		const UBendsEpisodeDefinition* Def = List[Index].LoadSynchronous();
		if (Def && Def->Episode == Episode)
		{
			return List.IsValidIndex(Index + 1) ? List[Index + 1].LoadSynchronous() : nullptr;
		}
	}
	return nullptr;
}

