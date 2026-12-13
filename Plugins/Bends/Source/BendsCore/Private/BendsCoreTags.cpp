// Copyright 2022 wevet works All Rights Reserved.


#include "BendsCoreTags.h"

namespace BendsCoreTags
{
	UE_DEFINE_GAMEPLAY_TAG(Episode, "Bends.Episode");
	UE_DEFINE_GAMEPLAY_TAG(Clock, "Bends.Clock");
	UE_DEFINE_GAMEPLAY_TAG(Flag, "Bends.Flag");

	UE_DEFINE_GAMEPLAY_TAG(Objective, "Bends.Objective");
	UE_DEFINE_GAMEPLAY_TAG(Trigger, "Bends.Trigger");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Bends_Action, "Bends.Action", "Beat action root");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Bends_State, "Bends.State", "Beat state root. A new tag replaces siblings under the same parent");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Bends_State_Clock_Show, "Bends.State.Clock.Show", "Show the operation clock");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Bends_State_Clock_Hide, "Bends.State.Clock.Hide", "Hide the operation clock");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Bends_View, "Bends.View", "Presentation view root");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Bends_View_Black, "Bends.View.Black", "Black screen. Holds the world");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Bends_View_Cinematic, "Bends.View.Cinematic", "Cutscene. Holds the world");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Bends_View_FPS, "Bends.View.FPS", "First person view");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Bends_View_ThirdPerson, "Bends.View.ThirdPerson", "Third person view");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Bends_View_Vehicle, "Bends.View.Vehicle", "In-vehicle view");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Bends_Action_Episode_Suspend, "Bends.Action.Episode.Suspend",
		"Sub episode part break. Saves the next beat and returns to the main episode");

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

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Bends_State_Radio_Jam, "Bends.State.Radio.Jam", "Radio jamming level");
	UE_DEFINE_GAMEPLAY_TAG(TAG_Bends_State_Radio_Jam_Off, "Bends.State.Radio.Jam.Off");
	UE_DEFINE_GAMEPLAY_TAG(TAG_Bends_State_Radio_Jam_Low, "Bends.State.Radio.Jam.Low");
	UE_DEFINE_GAMEPLAY_TAG(TAG_Bends_State_Radio_Jam_High, "Bends.State.Radio.Jam.High");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Bends_State_Radio_Jam_Cut, "Bends.State.Radio.Jam.Cut", "Radio is cut");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Bends_Action_Notebook_Add, "Bends.Action.Notebook.Add", "Param: notebook entry id");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Bends_Action_Video_Play, "Bends.Action.Video.Play", "Param: video id");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Bends_Action_Sequence_Play, "Bends.Action.Sequence.Play", "Param: sequence listener id");

	UE_DEFINE_GAMEPLAY_TAG(TAG_Bends_Trigger_Reach, "Bends.Trigger.Reach");
	UE_DEFINE_GAMEPLAY_TAG(TAG_Bends_Trigger_Interact, "Bends.Trigger.Interact");
	UE_DEFINE_GAMEPLAY_TAG(TAG_Bends_Trigger_Pickup, "Bends.Trigger.Pickup");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Bends_Choice_Style, "Bends.Choice.Style", "Choice widget style");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Bends_Choice_Style_Main, "Bends.Choice.Style.Main", "Main episode choices");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Bends_Choice_Style_Sub, "Bends.Choice.Style.Sub", "Sub episode choices");
}

