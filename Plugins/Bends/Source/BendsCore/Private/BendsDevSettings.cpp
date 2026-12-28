// Copyright 2022 wevet works All Rights Reserved.

#include "BendsDevSettings.h"
#include "BendsCoreSettings.h"
#include "Episode/BendsEpisodeDefinition.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(BendsDevSettings)

TArray<FName> UBendsDevSettings::GetEpisodeCodes() const
{
	TArray<FName> Codes;
	Codes.Add(NAME_None);

	for (const TSoftObjectPtr<UBendsEpisodeDefinition>& Entry : GetDefault<UBendsCoreSettings>()->Episodes)
	{
		if (const UBendsEpisodeDefinition* Definition = Entry.LoadSynchronous())
		{
			if (!Definition->BeatCode.IsNone())
			{
				Codes.Add(Definition->BeatCode);
			}
		}
	}
	return Codes;
}
