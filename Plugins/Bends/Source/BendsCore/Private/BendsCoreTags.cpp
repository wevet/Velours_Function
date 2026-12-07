// Copyright 2022 wevet works All Rights Reserved.


#include "BendsCoreTags.h"

namespace BendsCoreTags
{
	UE_DEFINE_GAMEPLAY_TAG(Episode, "Bends.Episode");
	UE_DEFINE_GAMEPLAY_TAG(Phase, "Bends.Phase");
	UE_DEFINE_GAMEPLAY_TAG(Clock, "Bends.Clock");
	UE_DEFINE_GAMEPLAY_TAG(Flag, "Bends.Flag");

	UE_DEFINE_GAMEPLAY_TAG(Objective, "Bends.Objective");
	UE_DEFINE_GAMEPLAY_TAG(Trigger, "Bends.Trigger");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Bends_Section, "Bends.Section", "Section root. Bends.Section.<EpisodeCode>.<Name>");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Bends_Point, "Bends.Point", "Point root. Bends.Point.<EpisodeCode>.<Name>");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Bends_Action, "Bends.Action", "Beat action root");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Bends_State, "Bends.State", "Beat state root. A new tag replaces siblings under the same parent");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Bends_State_Clock_Show, "Bends.State.Clock.Show", "Show the operation clock");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Bends_State_Clock_Hide, "Bends.State.Clock.Hide", "Hide the operation clock");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Bends_View, "Bends.View", "Presentation view root");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Bends_View_Black, "Bends.View.Black", "Black screen. Holds the world");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Bends_View_Cinematic, "Bends.View.Cinematic", "Cutscene. Holds the world");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Bends_View_FPS, "Bends.View.FPS", "First person view");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Bends_View_Vehicle, "Bends.View.Vehicle", "In-vehicle view");

	// ---- òbé“ ----
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Bends_Role, "Bends.Role", "Story role. The speaker itself is Character.Name.*");
	UE_DEFINE_GAMEPLAY_TAG(TAG_Bends_Role_Protagonist, "Bends.Role.Protagonist");
	UE_DEFINE_GAMEPLAY_TAG(TAG_Bends_Role_Partner, "Bends.Role.Partner");
	UE_DEFINE_GAMEPLAY_TAG(TAG_Bends_Role_Police, "Bends.Role.Police");
	UE_DEFINE_GAMEPLAY_TAG(TAG_Bends_Role_Investigator, "Bends.Role.Investigator");
	UE_DEFINE_GAMEPLAY_TAG(TAG_Bends_Role_Hostile, "Bends.Role.Hostile");
	UE_DEFINE_GAMEPLAY_TAG(TAG_Bends_Speaker_Narration, "Bends.Role.Narration");

}

