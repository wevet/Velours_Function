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
	UE_DEFINE_GAMEPLAY_TAG(TAG_Bends_Speaker_Protagonist, "Speaker.Protagonist");
	UE_DEFINE_GAMEPLAY_TAG(TAG_Bends_Speaker_Partner, "Speaker.Partner");

	UE_DEFINE_GAMEPLAY_TAG(TAG_Bends_Speaker_Police_Chief, "Speaker.Police.Chief");
	UE_DEFINE_GAMEPLAY_TAG(TAG_Bends_Speaker_Police_OfficerA, "Speaker.Police.OfficerA");
	UE_DEFINE_GAMEPLAY_TAG(TAG_Bends_Speaker_Police_OfficerB, "Speaker.Police.OfficerB");
	UE_DEFINE_GAMEPLAY_TAG(TAG_Bends_Speaker_Police_OfficerC, "Speaker.Police.OfficerC");

	UE_DEFINE_GAMEPLAY_TAG(TAG_Bends_Speaker_Investigator_LeadA, "Speaker.Investigator.LeadA");
	UE_DEFINE_GAMEPLAY_TAG(TAG_Bends_Speaker_Investigator_LeadB, "Speaker.Investigator.LeadB");
	UE_DEFINE_GAMEPLAY_TAG(TAG_Bends_Speaker_Investigator_Female, "Speaker.Investigator.Female");

	UE_DEFINE_GAMEPLAY_TAG(TAG_Bends_Speaker_Hostile_Masked, "Speaker.Hostile.Masked");
	UE_DEFINE_GAMEPLAY_TAG(TAG_Bends_Speaker_Hostile_LieutenantA, "Speaker.Hostile.LieutenantA");
	UE_DEFINE_GAMEPLAY_TAG(TAG_Bends_Speaker_Hostile_LieutenantB, "Speaker.Hostile.LieutenantB");

	UE_DEFINE_GAMEPLAY_TAG(TAG_Bends_Speaker_Radio, "Speaker.Radio");
	UE_DEFINE_GAMEPLAY_TAG(TAG_Bends_Speaker_Narration, "Speaker.Narration");

}

