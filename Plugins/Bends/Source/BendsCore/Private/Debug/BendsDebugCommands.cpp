// Copyright 2022 wevet works All Rights Reserved.

#if !UE_BUILD_SHIPPING

#include "CoreMinimal.h"
#include "HAL/IConsoleManager.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "BendsCore.h"
#include "BendsCoreSettings.h"
#include "Beat/BendsBeatScript.h"
#include "Beat/BendsBeatTypes.h"
#include "Beat/BendsPhaseDriver_Beats.h"
#include "Episode/BendsEpisodeRule.h"
#include "Episode/BendsEpisodeSubsystem.h"
#include "Progress/BendsProgressSubsystem.h"
#include "World/BendsEnvironmentSubsystem.h"
#include "World/BendsWorldTimeSubsystem.h"
#include "Episode/BendsEpisodeDefinition.h"
#include "Line/BendsVoiceSubsystem.h"

/**
 * テスト用のコンソールコマンド（マスター構成 20 章）。
 * どれも今動いているルール（サブを遊んでいればサブ）に効く。
 */
namespace BendsDebug
{
	UBendsEpisodeRule* GetRunningRule(UWorld* World)
	{
		UBendsEpisodeRule* Rule = World ? UBendsEpisodeSubsystem::FindActiveRule(World) : nullptr;
		if (!Rule || !Rule->IsRunning())
		{
			UE_LOG(LogBends, Warning, TEXT("[Debug] No running episode."));
			return nullptr;
		}
		return Rule;
	}

	UBendsPhaseDriver_Beats* GetBeatDriver(UWorld* World)
	{
		UBendsEpisodeRule* Rule = GetRunningRule(World);
		UBendsPhaseDriver_Beats* Driver = Rule ? Rule->GetCurrentDriver<UBendsPhaseDriver_Beats>() : nullptr;
		if (Rule && !Driver)
		{
			UE_LOG(LogBends, Warning, TEXT("[Debug] The current section is not driven by the beat table."));
		}
		return Driver;
	}

	int32 ParseCount(const TArray<FString>& Args, int32 Index)
	{
		return Args.IsValidIndex(Index) ? FMath::Max(1, FCString::Atoi(*Args[Index])) : 1;
	}

	template <typename TEnum>
	FString EnumName(TEnum Value)
	{
		return StaticEnum<TEnum>()->GetNameStringByValue(static_cast<int64>(Value));
	}

	void PrintFlags(const UBendsProgressSubsystem* Progress)
	{
		if (!Progress)
		{
			return;
		}

		TArray<TPair<FGameplayTag, int32>> Sorted = Progress->GetAllFlags().Array();
		Sorted.Sort([](const TPair<FGameplayTag, int32>& A, const TPair<FGameplayTag, int32>& B)
		{
			return A.Key.ToString() < B.Key.ToString();
		});

		UE_LOG(LogBends, Display, TEXT("[Status] Flags (%d)"), Sorted.Num());
		for (const TPair<FGameplayTag, int32>& Pair : Sorted)
		{
			UE_LOG(LogBends, Display, TEXT("    %s = %d"), *Pair.Key.ToString(), Pair.Value);
		}
	}

	void Status(const TArray<FString>& Args, UWorld* World)
	{
		const UBendsEpisodeSubsystem* Episodes = World ? UBendsEpisodeSubsystem::Get(World) : nullptr;
		UBendsEpisodeRule* Rule = Episodes ? Episodes->GetActiveRule() : nullptr;
		if (!Rule)
		{
			UE_LOG(LogBends, Display, TEXT("[Status] No episode."));
		}
		else
		{
			UE_LOG(LogBends, Display, TEXT("[Status] Episode %s%s  Section %s%s"),
				*Rule->GetEpisodeId().ToString(),
				Rule->IsSubEpisode() ? TEXT(" (sub)") : TEXT(""),
				*Rule->GetCurrentSection().ToString(),
				Rule->IsRunning() ? TEXT("") : TEXT("  (not running)"));

			const UBendsPhaseDriver_Beats* Driver = Rule->GetCurrentDriver<UBendsPhaseDriver_Beats>();
			if (const FBendsBeat* Beat = Driver ? Driver->GetCurrentBeatData() : nullptr)
			{
				UE_LOG(LogBends, Display, TEXT("[Status] Beat %s  Type %s  Advance %s  %.1f / %.1f s"),
					*Beat->Name.ToString(), *EnumName(Beat->Type), *EnumName(Beat->Advance),
					Driver->GetTimeInBeat(), Beat->Duration);

				const TArray<int32>& Counts = Driver->GetTermCounts();
				for (int32 Index = 0; Index < Beat->Complete.Num(); ++Index)
				{
					const FBendsCompleteTerm& Term = Beat->Complete[Index];
					UE_LOG(LogBends, Display, TEXT("    %s%s%s  %d/%d"),
						*Term.Tag.ToString(),
						Term.Target.IsNone() ? TEXT("") : TEXT(":"),
						Term.Target.IsNone() ? TEXT("") : *Term.Target.ToString(),
						Counts.IsValidIndex(Index) ? Counts[Index] : 0, Term.Count);
				}
			}
		}

		PrintFlags(UBendsProgressSubsystem::Get(World));

		if (const UBendsEnvironmentSubsystem* Environment = UBendsEnvironmentSubsystem::Get(World))
		{
			UE_LOG(LogBends, Display, TEXT("[Status] Environment %s"), *Environment->GetState().ToString());
		}

		if (const UBendsWorldTimeSubsystem* WorldTime = UBendsWorldTimeSubsystem::Get(World))
		{
			const int32 Minutes = FMath::FloorToInt32(WorldTime->GetHours() * 60.f);
			UE_LOG(LogBends, Display, TEXT("[Status] World time %02d:%02d  (scale %.1f)"),
				Minutes / 60, Minutes % 60, WorldTime->GetScale());
		}
	}

	void Trigger(const TArray<FString>& Args, UWorld* World)
	{
		if (Args.Num() == 0)
		{
			UE_LOG(LogBends, Warning, TEXT("Usage: Bends.Trigger <Name>[:Target] [Count]"));
			return;
		}

		UBendsEpisodeRule* Rule = GetRunningRule(World);
		if (!Rule)
		{
			return;
		}

		FString Name = Args[0];
		FString Target;
		FString Left;
		if (Args[0].Split(TEXT(":"), &Left, &Target))
		{
			Name = Left;
		}

		const FGameplayTag Tag = FBendsBeatScript::MakeTag(GetDefault<UBendsCoreSettings>()->TriggerTagPrefix, Name);
		if (!Tag.IsValid())
		{
			return;
		}

		FBendsTriggerContext Context;
		Context.Instigator = UGameplayStatics::GetPlayerPawn(World, 0);
		Context.TargetName = Target.IsEmpty() ? NAME_None : FName(*Target);

		const int32 Count = ParseCount(Args, 1);
		for (int32 Index = 0; Index < Count; ++Index)
		{
			Rule->SendTrigger(Tag, Context);
		}
	}

	void Objective(const TArray<FString>& Args, UWorld* World)
	{
		if (Args.Num() == 0)
		{
			UE_LOG(LogBends, Warning, TEXT("Usage: Bends.Objective <Name> [Count]"));
			return;
		}

		UBendsEpisodeRule* Rule = GetRunningRule(World);
		if (!Rule)
		{
			return;
		}

		const FGameplayTag Tag = FBendsBeatScript::MakeTag(GetDefault<UBendsCoreSettings>()->ObjectiveTagPrefix, Args[0]);
		if (!Tag.IsValid())
		{
			return;
		}

		const int32 Count = ParseCount(Args, 1);
		for (int32 Index = 0; Index < Count; ++Index)
		{
			if (!Rule->NotifyObjective(Tag))
			{
				UE_LOG(LogBends, Warning, TEXT("[Debug] %s was not counted by the current beat."), *Tag.ToString());
				break;
			}
		}
	}

	void Flag(const TArray<FString>& Args, UWorld* World)
	{
		UBendsProgressSubsystem* Progress = UBendsProgressSubsystem::Get(World);
		if (!Progress)
		{
			return;
		}

		if (Args.Num() == 0)
		{
			PrintFlags(Progress);
			return;
		}

		// 空白で区切られていてもつなげて読む（E1.X = 1）
		const FString Source = FString::Join(Args, TEXT(""));
		TArray<FBendsFlagWrite> Writes;
		FBendsBeatScript::ParseFlagWrites(GetDefault<UBendsCoreSettings>()->FlagTagPrefix, Source, Writes);
		FBendsBeatScript::ApplyFlags(Writes, Progress);

		for (const FBendsFlagWrite& Write : Writes)
		{
			UE_LOG(LogBends, Display, TEXT("[Debug] %s = %d"), *Write.Flag.ToString(), Progress->GetFlag(Write.Flag));
		}
	}

	void Skip(const TArray<FString>& Args, UWorld* World)
	{
		if (UBendsPhaseDriver_Beats* Driver = GetBeatDriver(World))
		{
			UE_LOG(LogBends, Warning, TEXT("[Debug] Skip %s"), *Driver->GetCurrentBeat().ToString());
			Driver->CompleteCurrentBeat();
		}
	}

	void GoTo(const TArray<FString>& Args, UWorld* World)
	{
		if (Args.Num() == 0)
		{
			UE_LOG(LogBends, Warning, TEXT("Usage: Bends.GoTo <Beat>"));
			return;
		}

		if (UBendsPhaseDriver_Beats* Driver = GetBeatDriver(World))
		{
			Driver->JumpTo(FName(*Args[0]));
		}
	}

	void Play(const TArray<FString>& Args, UWorld* World)
	{
		UBendsEpisodeSubsystem* Episodes = World ? UBendsEpisodeSubsystem::Get(World) : nullptr;
		if (!Episodes)
		{
			return;
		}

		// コードがなければ、今の本筋をやり直す
		const UBendsEpisodeDefinition* Definition = nullptr;
		if (Args.Num() > 0)
		{
			Definition = UBendsCoreSettings::FindEpisodeByCode(FName(*Args[0]));
		}
		else if (const UBendsEpisodeRule* Main = Episodes->GetMainRule())
		{
			Definition = Main->GetDefinition();
		}

		if (!Definition || Definition->Kind != EBendsEpisodeKind::Main)
		{
			UE_LOG(LogBends, Warning, TEXT("Usage: Bends.Play [Code]  (a main episode in the settings, e.g. PR, E1)"));
			return;
		}

		// 前のエピソードの台詞を止める
		if (UBendsVoiceSubsystem* Voice = UBendsVoiceSubsystem::Get(World))
		{
			Voice->StopAll();
		}

		// 進行を消す。空は今のまま引き継ぐ（エピソードの最初の行の環境で変わる）
		if (UBendsProgressSubsystem* Progress = UBendsProgressSubsystem::Get(World))
		{
			const UBendsEnvironmentSubsystem* Environment = UBendsEnvironmentSubsystem::Get(World);
			const FBendsEnvironmentState Current = Environment ? Environment->GetState() : FBendsEnvironmentState();
			Progress->ResetProgress();
			Progress->SetEnvironment(Current);
		}

		UE_LOG(LogBends, Warning, TEXT("[Debug] Play %s"), *Definition->BeatCode.ToString());
		Episodes->StartEpisode(Definition);
	}

	FAutoConsoleCommandWithWorldAndArgs StatusCommand(
		TEXT("Bends.Status"),
		TEXT("Print the current episode, beat, flags, environment and world time."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Status));

	FAutoConsoleCommandWithWorldAndArgs TriggerCommand(
		TEXT("Bends.Trigger"),
		TEXT("Send a trigger. Bends.Trigger <Name>[:Target] [Count]  e.g. Bends.Trigger Pickup:Pills"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Trigger));

	FAutoConsoleCommandWithWorldAndArgs ObjectiveCommand(
		TEXT("Bends.Objective"),
		TEXT("Complete an objective. Bends.Objective <Name> [Count]"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Objective));

	FAutoConsoleCommandWithWorldAndArgs FlagCommand(
		TEXT("Bends.Flag"),
		TEXT("Write flags (E1.X=1;E2.Y+=1). Without arguments, print all flags."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Flag));

	FAutoConsoleCommandWithWorldAndArgs SkipCommand(
		TEXT("Bends.Skip"),
		TEXT("Finish the current beat (FlagsExit, Branch and Next apply)."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Skip));

	FAutoConsoleCommandWithWorldAndArgs GoToCommand(
		TEXT("Bends.GoTo"),
		TEXT("Jump to a beat without exiting the current one. Bends.GoTo <Beat>"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&GoTo));

	FAutoConsoleCommandWithWorldAndArgs PlayCommand(
		TEXT("Bends.Play"),
		TEXT("Reset progress and start a main episode from the beginning. Bends.Play [Code]  e.g. Bends.Play E1"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Play));

}

#endif // !UE_BUILD_SHIPPING

