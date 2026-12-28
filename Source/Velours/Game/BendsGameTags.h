// Copyright 2022 wevet works All Rights Reserved.

#pragma once

#include "NativeGameplayTags.h"

/**
 * 物語のデータのタグ（Bends のデータの根の下に、ゲームの側で足すもの）。
 * CSV には頭の部分を除いた短縮形で書く（Bends.Action.Voicemail.Play → Voicemail.Play）。
 * CSV を書きながら、必要な分を足す。
 */
namespace BendsGameTags
{
	// Bends.Episode.*（エピソードの定義の Episode）
	namespace Episode
	{
		namespace Part1
		{
			VELOURS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(PR);	// Prologue
			VELOURS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(E1);
			VELOURS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(E2);
			VELOURS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(E3);
			VELOURS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(E4);
			VELOURS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(EL);	// Epilogue
		}
	}

	// Bends.Action.*（進行の表の Actions）
	namespace Action
	{
		VELOURS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Voicemail_Play);			// 留守電の画面を出す（音声は台詞で流れる）
		VELOURS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Voicemail_EnableReplay);	// 留守電をもう一度再生できるようにする
		VELOURS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Sound_Play);				// 引数：音の ID
		VELOURS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Weapon_Draw);
		VELOURS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Phone_RemoteHangup);		// 向こうから切れる
		VELOURS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Phone_ShowTime);			// 自分の携帯の画面に時刻
	}

	// Bends.Trigger.*（進行の表の Complete。Advance が Trigger のとき）
	namespace Trigger
	{
		VELOURS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Weapon_Fire);
		VELOURS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(CheckPulse);
		VELOURS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Phone_Answer);
		VELOURS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Phone_Open);
		VELOURS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Phone_Inspect);
		VELOURS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Carry);
		VELOURS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Dispose);
		VELOURS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Notebook_Write);
		VELOURS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Inspect);
		VELOURS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Combat_Clear);
		VELOURS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Photo_Take);
	}

	// Bends.State.*（進行の表の States。同じ親の下は置き換わる）
	namespace State
	{
		VELOURS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Player_Panic_High);
		VELOURS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Player_Panic_Calm);
	}

	namespace Flag
	{
		namespace E1
		{
			VELOURS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(AskedCommand);
		}
	}
}

