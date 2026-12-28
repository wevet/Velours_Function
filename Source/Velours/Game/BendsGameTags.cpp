// Copyright 2022 wevet works All Rights Reserved.

#include "BendsGameTags.h"

namespace BendsGameTags
{
	namespace Episode
	{
		namespace Part1
		{
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(PR, "Bends.Episode.PR", "Prologue");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(E1, "Bends.Episode.E1", "Episode 1");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(E2, "Bends.Episode.E2", "Episode 2");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(E3, "Bends.Episode.E3", "Episode 3");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(E4, "Bends.Episode.E4", "Episode 4");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(EL, "Bends.Episode.EL", "Epilogue");
		}
	}

	namespace Action
	{
		UE_DEFINE_GAMEPLAY_TAG_COMMENT(Voicemail_Play, "Bends.Action.Voicemail.Play", "Show the voicemail screen. The audio is played by the lines.");
		UE_DEFINE_GAMEPLAY_TAG_COMMENT(Voicemail_EnableReplay, "Bends.Action.Voicemail.EnableReplay", "Allow the player to replay the voicemail.");
		UE_DEFINE_GAMEPLAY_TAG_COMMENT(Sound_Play, "Bends.Action.Sound.Play", "Param: sound id");
		UE_DEFINE_GAMEPLAY_TAG_COMMENT(Weapon_Draw, "Bends.Action.Weapon.Draw", "Draw the weapon.");
		UE_DEFINE_GAMEPLAY_TAG_COMMENT(Phone_RemoteHangup, "Bends.Action.Phone.RemoteHangup", "The other side hangs up.");
		UE_DEFINE_GAMEPLAY_TAG_COMMENT(Phone_ShowTime, "Bends.Action.Phone.ShowTime", "Show the time on the player's phone.");
	}

	namespace Trigger
	{
		UE_DEFINE_GAMEPLAY_TAG_COMMENT(Weapon_Fire, "Bends.Trigger.Weapon.Fire", "The player fired.");
		UE_DEFINE_GAMEPLAY_TAG_COMMENT(CheckPulse, "Bends.Trigger.CheckPulse", "Target: person");
		UE_DEFINE_GAMEPLAY_TAG_COMMENT(Phone_Answer, "Bends.Trigger.Phone.Answer", "Target: phone");
		UE_DEFINE_GAMEPLAY_TAG_COMMENT(Phone_Open, "Bends.Trigger.Phone.Open", "Target: phone");
		UE_DEFINE_GAMEPLAY_TAG_COMMENT(Phone_Inspect, "Bends.Trigger.Phone.Inspect", "Target: phone");
		UE_DEFINE_GAMEPLAY_TAG_COMMENT(Carry, "Bends.Trigger.Carry", "Target: person or object");
		UE_DEFINE_GAMEPLAY_TAG_COMMENT(Dispose, "Bends.Trigger.Dispose", "Target: object");
		UE_DEFINE_GAMEPLAY_TAG_COMMENT(Notebook_Write, "Bends.Trigger.Notebook.Write", "The player wrote in the notebook.");
		UE_DEFINE_GAMEPLAY_TAG_COMMENT(Inspect, "Bends.Trigger.Inspect", "Target: object");
		UE_DEFINE_GAMEPLAY_TAG_COMMENT(Combat_Clear, "Bends.Trigger.Combat.Clear", "Target: enemy group");
		UE_DEFINE_GAMEPLAY_TAG_COMMENT(Photo_Take, "Bends.Trigger.Photo.Take", "Target: object");
	}

	namespace State
	{
		UE_DEFINE_GAMEPLAY_TAG_COMMENT(Player_Panic_High, "Bends.State.Player.Panic.High", "Narrowed view, heavy shake.");
		UE_DEFINE_GAMEPLAY_TAG_COMMENT(Player_Panic_Calm, "Bends.State.Player.Panic.Calm", "Breathing settles, slower movement.");
	}

	namespace Flag
	{
		namespace E1
		{
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(AskedCommand, "Bends.Flag.E1.AskedCommand", "0: took the east stairs, 1: called command (Marlow).");
		}
	}
}