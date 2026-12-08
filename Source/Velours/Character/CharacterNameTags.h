// Copyright 2022 wevet works All Rights Reserved.

#pragma once

#include "NativeGameplayTags.h"

/**
* Tags for character names. Character.Name.<Full Name>
* Set this in AVBaseHuman::HumanNameTag, and use the same tag for the speaker (Speaker) of the line.
* Since matching is exact (MatchesTagExact), Unknown and its child tags are treated as separate speakers.
* Place C++ variables in a namespace specific to each Part (do not include Part in the tag string).
*/
namespace CharacterNameTags
{
	VELOURS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Root);

	namespace Part1
	{
		// ---- 主人公 ----
		VELOURS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(JoannaWren);
		VELOURS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(PaulMarlow);

		VELOURS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(LeonardAsh);
		VELOURS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(DesmondClarke);
		VELOURS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(GaryMercer);

		VELOURS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(JanetMoss);
		VELOURS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(DanielCheung);
		VELOURS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(GarethRees);
		VELOURS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(CraigHughes);

		VELOURS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(EmmaMarlow);
		VELOURS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(DarrenCoyle);

		VELOURS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Greyman);// 電話の声
		VELOURS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Mastermind);
		VELOURS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Dispatch);// 無線の指令

		// 名前のない話者
		VELOURS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Unknown);
		VELOURS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Unknown_Executor01);
		VELOURS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Unknown_Executor02);
		// 覆面の男（Executor とは別人）
		VELOURS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Unknown_MaskedMan);
		// 団地の住民
		VELOURS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Unknown_Resident01);
		VELOURS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Unknown_Resident02);
		VELOURS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Unknown_Resident03);
	}
}


