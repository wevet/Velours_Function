// Copyright 2022 wevet works All Rights Reserved.

#include "Beat/BendsPhaseDriver_Beats.h"
#include "Beat/BendsBeatEpisodeRule.h"
#include "BendsCore.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(BendsPhaseDriver_Beats)

void UBendsPhaseDriver_Beats::OnBegin()
{
	if (UBendsBeatEpisodeRule* Rule = GetBeatRule())
	{
		const FBendsSectionId& Section = Rule->GetCurrentSection();

		bool bBeatEntered = false;
		const FName ResumeBeat = Rule->ConsumeResumeBeat(bBeatEntered);

		// 段階 2 の確認用：このセクションの行を並べるだけ
		for (const FBendsBeat& Beat : Rule->GetScript().GetBeats())
		{
			if (Beat.Section == Section)
			{
				UE_LOG(LogBends, Log, TEXT("[Beats] %s %s"), *Section.ToString(), *Beat.Name.ToString());
			}
		}
		if (!ResumeBeat.IsNone())
		{
			UE_LOG(LogBends, Log, TEXT("[Beats] Resume from %s%s"), *ResumeBeat.ToString(), bBeatEntered ? TEXT(" (entered)") : TEXT(""));
		}
	}

	Finish();
}

UBendsBeatEpisodeRule* UBendsPhaseDriver_Beats::GetBeatRule() const
{
	return Cast<UBendsBeatEpisodeRule>(GetRule());
}

