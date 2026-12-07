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

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Bends_Role, "Bends.Role", "Story role. The speaker itself is Character.Name.*");
	UE_DEFINE_GAMEPLAY_TAG(TAG_Bends_Role_Protagonist, "Bends.Role.Protagonist");
	UE_DEFINE_GAMEPLAY_TAG(TAG_Bends_Role_Partner, "Bends.Role.Partner");
	UE_DEFINE_GAMEPLAY_TAG(TAG_Bends_Role_Police, "Bends.Role.Police");
	UE_DEFINE_GAMEPLAY_TAG(TAG_Bends_Role_Investigator, "Bends.Role.Investigator");
	UE_DEFINE_GAMEPLAY_TAG(TAG_Bends_Role_Hostile, "Bends.Role.Hostile");
	UE_DEFINE_GAMEPLAY_TAG(TAG_Bends_Role_Narration, "Bends.Role.Narration");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Bends_Expression, "Bends.Expression", "Facial expression. Names match EAudioDrivenAnimationMood");
	UE_DEFINE_GAMEPLAY_TAG(TAG_Bends_Expression_Neutral, "Bends.Expression.Neutral");
	UE_DEFINE_GAMEPLAY_TAG(TAG_Bends_Expression_Happiness, "Bends.Expression.Happiness");
	UE_DEFINE_GAMEPLAY_TAG(TAG_Bends_Expression_Sadness, "Bends.Expression.Sadness");
	UE_DEFINE_GAMEPLAY_TAG(TAG_Bends_Expression_Disgust, "Bends.Expression.Disgust");
	UE_DEFINE_GAMEPLAY_TAG(TAG_Bends_Expression_Anger, "Bends.Expression.Anger");
	UE_DEFINE_GAMEPLAY_TAG(TAG_Bends_Expression_Surprise, "Bends.Expression.Surprise");
	UE_DEFINE_GAMEPLAY_TAG(TAG_Bends_Expression_Fear, "Bends.Expression.Fear");
	UE_DEFINE_GAMEPLAY_TAG(TAG_Bends_Expression_Confidence, "Bends.Expression.Confidence");
	UE_DEFINE_GAMEPLAY_TAG(TAG_Bends_Expression_Excitement, "Bends.Expression.Excitement");
	UE_DEFINE_GAMEPLAY_TAG(TAG_Bends_Expression_Boredom, "Bends.Expression.Boredom");
	UE_DEFINE_GAMEPLAY_TAG(TAG_Bends_Expression_Playfulness, "Bends.Expression.Playfulness");
	UE_DEFINE_GAMEPLAY_TAG(TAG_Bends_Expression_Confusion, "Bends.Expression.Confusion");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Bends_Section, "Bends.Section", "Section kind. Phases are numbered by their order in the episode");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Bends_Section_Start, "Bends.Section.Start", "Episode start");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Bends_Section_Phase, "Bends.Section.Phase", "Repeated phase. Phase1, Phase2 ... by order");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Bends_Section_End, "Bends.Section.End", "Episode end");
}

