// Copyright 2022 wevet works All Rights Reserved.

#include "BendsCoreSettings.h"
#include "Episode/BendsEpisodeDefinition.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(BendsCoreSettings)

const UBendsEpisodeDefinition* UBendsCoreSettings::FindEpisode(const FGameplayTag& Episode)
{
	for (const TSoftObjectPtr<UBendsEpisodeDefinition>& Soft : GetDefault<UBendsCoreSettings>()->Episodes)
	{
		// 定義は小さいので同期で読む
		const UBendsEpisodeDefinition* Def = Soft.LoadSynchronous();
		if (Def && Def->Episode == Episode)
		{
			return Def;
		}
	}
	return nullptr;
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

