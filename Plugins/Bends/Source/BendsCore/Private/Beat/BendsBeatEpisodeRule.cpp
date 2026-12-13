// Copyright 2022 wevet works All Rights Reserved.

#include "Beat/BendsBeatEpisodeRule.h"
#include "Beat/BendsPhaseDriver_Beats.h"
#include "Beat/BendsBeatSubsystem.h"
#include "Episode/BendsEpisodeDefinition.h"
#include "Episode/BendsOperationClock.h"
#include "Line/BendsLineSubsystem.h"
#include "Line/BendsSubtitleSubsystem.h"
#include "BendsCoreTags.h"
#include "BendsCore.h"


#include "World/BendsPoint.h"
#include "World/BendsPointSubsystem.h"
#include "Engine/DataTable.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Internationalization/StringTable.h"
#include "WorldPartition/DataLayer/DataLayerAsset.h"
#include "WorldPartition/DataLayer/DataLayerManager.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(BendsBeatEpisodeRule)

#pragma region Episode
void UBendsBeatEpisodeRule::BuildSections()
{
	const UBendsEpisodeDefinition* RawDefinition = GetDefinition();
	if (!RawDefinition)
	{
		UE_LOG(LogBends, Error, TEXT("[BeatRule] No episode definition."));
		return;
	}

	// 進行の表と選択肢
	Script.Build(RawDefinition->BeatTable.LoadSynchronous(), RawDefinition->BeatCode);
	Script.BuildChoices(RawDefinition->ChoiceTable.LoadSynchronous(), RawDefinition->LineStringTable.LoadSynchronous());

	// 表のセクションが、定義にあるか（Phase5 と書いたのに、定義のフェーズが 4 つしかない、など）
	for (const FBendsSectionId& Section : Script.GetSections())
	{
		if (!RawDefinition->IsValidSection(Section))
		{
			UE_LOG(LogBends, Error, TEXT("[BeatRule] %s is used in the beat table, but the definition has %d phases."),
				*Section.ToString(), RawDefinition->GetPhaseCount());
		}
	}

	// Start、Phase1〜N、End の順に登録する（行のないセクションは、すぐ次へ進む）
	AddSection<UBendsPhaseDriver_Beats>(FBendsSectionId::MakeStart());
	for (int32 Index = 0; Index < RawDefinition->GetPhaseCount(); ++Index)
	{
		AddSection<UBendsPhaseDriver_Beats>(FBendsSectionId::MakePhase(Index + 1));
	}
	AddSection<UBendsPhaseDriver_Beats>(FBendsSectionId::MakeEnd());

	// 時計。時刻と速さは行（ClockSet、ClockScale、ClockHold）で決める
	CreateClock({}, {});
}

void UBendsBeatEpisodeRule::OnEpisodeBegin()
{
	const UBendsEpisodeDefinition* RawDefinition = GetDefinition();
	if (!RawDefinition)
	{
		return;
	}

	// 前に同じエピソードを遊んだときのアクションを忘れる
	if (UBendsBeatSubsystem* BeatSubsystem = UBendsBeatSubsystem::Get(this))
	{
		BeatSubsystem->ClearHistory(RawDefinition->BeatCode);
	}

	LoadLines();
	SetDataLayers(RawDefinition->EpisodeDataLayers, EDataLayerRuntimeState::Activated);
	ActiveLayerSection = FBendsSectionId();
	bPlayerPlaced = false;

	ActiveStates.Reset();
	RefreshClockDisplay();
}

void UBendsBeatEpisodeRule::OnEpisodeResumed()
{
	// サブの間に台詞の表が切り替わっているので、読み直す
	LoadLines();
	RefreshClockDisplay();
}

void UBendsBeatEpisodeRule::OnSectionEntered(const FBendsSectionId& Section)
{
	ApplySectionDataLayers(Section);

	// エピソードの始まり（と再開）のときだけ、プレイヤーを地点に置く
	if (!bPlayerPlaced)
	{
		int32 PointIndex = 0;
		if (const FBendsBeat* RawResumeBeat = Script.FindBeat(GetResumeBeat()))
		{
			PointIndex = RawResumeBeat->Point;
		}
		PreparePlayer(Section, PointIndex);
		bPlayerPlaced = true;
	}
}

void UBendsBeatEpisodeRule::Shutdown()
{
	if (const UBendsEpisodeDefinition* RawDefinition = GetDefinition())
	{
		if (UBendsBeatSubsystem* BeatSubsystem = UBendsBeatSubsystem::Get(this))
		{
			BeatSubsystem->ClearHistory(RawDefinition->BeatCode);
		}
	}

	RestorePlayer();

	// このエピソードの Data Layer を外す
	if (const UBendsEpisodeDefinition* RawDefinition = GetDefinition())
	{
		if (const FBendsSectionDefinition* Active = ActiveLayerSection.IsValid() ? RawDefinition->FindSection(ActiveLayerSection) : nullptr)
		{
			SetDataLayers(Active->DataLayers, EDataLayerRuntimeState::Unloaded);
		}
		SetDataLayers(RawDefinition->EpisodeDataLayers, EDataLayerRuntimeState::Unloaded);
	}
	ActiveLayerSection = FBendsSectionId();

	Super::Shutdown();
}

void UBendsBeatEpisodeRule::LoadLines() const
{
	const UBendsEpisodeDefinition* RawDefinition = GetDefinition();
	UBendsLineSubsystem* Lines = UBendsLineSubsystem::Get(this);
	if (RawDefinition && Lines)
	{
		Lines->LoadEpisodeLines(RawDefinition->BeatCode, RawDefinition->LineTable, RawDefinition->LineStringTable);
		Lines->SetHiddenSpeakers(RawDefinition->HiddenSpeakers);
	}
}
#pragma endregion


#pragma region DataLayer
void UBendsBeatEpisodeRule::ApplySectionDataLayers(const FBendsSectionId& Section)
{
	const UBendsEpisodeDefinition* RawDefinition = GetDefinition();
	if (!RawDefinition)
	{
		return;
	}

	const FBendsSectionDefinition* NewSection = RawDefinition->FindSection(Section);
	const FBendsSectionDefinition* OldSection = ActiveLayerSection.IsValid() ? RawDefinition->FindSection(ActiveLayerSection) : nullptr;

	// 前のセクションの Data Layer のうち、新しいセクションで使わないものを外す
	if (OldSection)
	{
		for (const TObjectPtr<const UDataLayerAsset>& Layer : OldSection->DataLayers)
		{
			if (!NewSection || !NewSection->DataLayers.Contains(Layer))
			{
				SetDataLayer(Layer, EDataLayerRuntimeState::Unloaded);
			}
		}
	}

	if (NewSection)
	{
		SetDataLayers(NewSection->DataLayers, EDataLayerRuntimeState::Activated);
	}
	ActiveLayerSection = Section;
}

void UBendsBeatEpisodeRule::SetDataLayers(const TArray<TObjectPtr<const UDataLayerAsset>>& Layers, EDataLayerRuntimeState State) const
{
	for (const TObjectPtr<const UDataLayerAsset>& Layer : Layers)
	{
		SetDataLayer(Layer, State);
	}
}

void UBendsBeatEpisodeRule::SetDataLayer(const UDataLayerAsset* Layer, EDataLayerRuntimeState State) const
{
	if (!Layer)
	{
		return;
	}

	UDataLayerManager* Manager = UDataLayerManager::GetDataLayerManager(this);
	if (!Manager)
	{
		UE_LOG(LogBends, Warning, TEXT("[BeatRule] No DataLayerManager (is World Partition enabled?)."));
		return;
	}

	if (const UDataLayerInstance* Instance = Manager->GetDataLayerInstanceFromAsset(Layer))
	{
		Manager->SetDataLayerInstanceRuntimeState(Instance, State);
	}
	else
	{
		UE_LOG(LogBends, Warning, TEXT("[BeatRule] Data layer %s is not in this world."), *GetNameSafe(Layer));
	}
}
#pragma endregion


#pragma region Player
void UBendsBeatEpisodeRule::PreparePlayer(const FBendsSectionId& Section, int32 PointIndex)
{
	UWorld* World = GetWorld();
	APlayerController* Controller = World ? World->GetFirstPlayerController() : nullptr;
	const UBendsPointSubsystem* Points = World ? World->GetSubsystem<UBendsPointSubsystem>() : nullptr;
	if (!Controller)
	{
		return;
	}

	APawn* Current = Controller->GetPawn();
	const ABendsPoint* Point = Points ? Points->FindPoint(GetEpisodeId(), Section, PointIndex) : nullptr;

	const FVector Location = Point ? Point->GetActorLocation() : (Current ? Current->GetActorLocation() : FVector::ZeroVector);
	const FRotator Rotation = Point ? Point->GetActorRotation() : Controller->GetControlRotation();

	const UBendsEpisodeDefinition* RawDefinition = GetDefinition();
	UClass* WantedClass = RawDefinition ? RawDefinition->PlayerPawnClass.LoadSynchronous() : nullptr;

	if (WantedClass && (!Current || !Current->IsA(WantedClass)))
	{
		// 操作するキャラクターが違う → 出して入れ替える
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

		APawn* NewPawn = World->SpawnActor<APawn>(WantedClass, Location, Rotation, Params);
		if (!NewPawn)
		{
			UE_LOG(LogBends, Error, TEXT("[BeatRule] Failed to spawn %s"), *GetNameSafe(WantedClass));
			return;
		}

		EpisodePawn = NewPawn;
		Controller->Possess(NewPawn);

		if (Current)
		{
			if (IsSubEpisode())
			{
				// サブが終わったら戻すので、隠して残す
				PreviousPawn = Current;
				Current->SetActorHiddenInGame(true);
				Current->SetActorEnableCollision(false);
				Current->SetActorTickEnabled(false);
			}
			else
			{
				Current->Destroy();
			}
		}
	}
	else if (Current && Point)
	{
		// 同じキャラクター → 地点へ移す（サブなら戻す位置を覚える）
		if (IsSubEpisode())
		{
			bHasReturnTransform = true;
			ReturnLocation = Current->GetActorLocation();
			ReturnRotation = Controller->GetControlRotation();
		}
		Current->TeleportTo(Location, Rotation);
	}

	if (Point)
	{
		Controller->SetControlRotation(Rotation);
	}

	UE_LOG(LogBends, Log, TEXT("[BeatRule] Player prepared at %s %s #%d"), *GetEpisodeId().ToString(), *Section.ToString(), PointIndex);
}

void UBendsBeatEpisodeRule::RestorePlayer()
{
	if (!IsSubEpisode())
	{
		return;
	}

	UWorld* World = GetWorld();
	APlayerController* Controller = World ? World->GetFirstPlayerController() : nullptr;
	if (!Controller)
	{
		return;
	}

	if (APawn* Previous = PreviousPawn.Get())
	{
		// 入れ替えたキャラクターを元に戻す
		Previous->SetActorHiddenInGame(false);
		Previous->SetActorEnableCollision(true);
		Previous->SetActorTickEnabled(true);
		Controller->Possess(Previous);

		if (APawn* SubPawn = EpisodePawn.Get())
		{
			SubPawn->Destroy();
		}
	}
	else if (bHasReturnTransform)
	{
		// 同じキャラクター → 元の位置へ戻す
		if (APawn* Pawn = Controller->GetPawn())
		{
			Pawn->TeleportTo(ReturnLocation, ReturnRotation);
		}
		Controller->SetControlRotation(ReturnRotation);
	}

	PreviousPawn.Reset();
	EpisodePawn.Reset();
	bHasReturnTransform = false;
}
#pragma endregion


#pragma region State
void UBendsBeatEpisodeRule::ApplyStates(const FGameplayTagContainer& States)
{
	if (States.IsEmpty())
	{
		return;
	}

	for (const FGameplayTag& State : States)
	{
		// 同じ親の下の兄弟を外してから足す
		const FGameplayTag Parent = State.RequestDirectParent();
		TArray<FGameplayTag> Siblings;
		for (const FGameplayTag& Active : ActiveStates)
		{
			if (Active.RequestDirectParent() == Parent)
			{
				Siblings.Add(Active);
			}
		}
		for (const FGameplayTag& Sibling : Siblings)
		{
			ActiveStates.RemoveTag(Sibling);
		}
		ActiveStates.AddTag(State);
	}

	UE_LOG(LogBends, Log, TEXT("[BeatRule] States: %s"), *ActiveStates.ToStringSimple());
	StatesChanged.Broadcast(ActiveStates);
	RefreshClockDisplay();
}

void UBendsBeatEpisodeRule::RefreshClockDisplay() const
{
	if (UBendsSubtitleSubsystem* Subtitles = UBendsSubtitleSubsystem::Get(this))
	{
		Subtitles->SetClockSource(GetClock());
		Subtitles->SetClockVisible(HasState(BendsCoreTags::TAG_Bends_State_Clock_Show));
	}
}
#pragma endregion
