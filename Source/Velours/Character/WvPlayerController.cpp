// Copyright 2022 wevet works All Rights Reserved.

#include "WvPlayerController.h"
#include "PlayerCharacter.h"
#include "Vehicle/WvWheeledVehiclePawn.h"
#include "Vehicle/VehicleUIController.h"
#include "Component/QTEActionComponent.h"
#include "UI/UMGManager.h"
#include "UI/MinimapUIController.h"
#include "Game/WvGameInstance.h"
#include "Game/CharacterInstanceSubsystem.h"
#include "Game/MinimapCaptureActor.h"

#include "UI/DialogueChoiceWidget.h"
#include "Dialogue/DialogueSubsystem.h"
#include "Dialogue/DialogueGameplayTags.h"
#include "Choice/BendsChoiceSubsystem.h"
#include "UI/DialogueChoiceUISubsystem.h"

#include "Engine/World.h"
#include "BasePlayerState.h"


#include UE_INLINE_GENERATED_CPP_BY_NAME(WvPlayerController)


AWvPlayerController::AWvPlayerController(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	WvInputEventComponent = ObjectInitializer.CreateDefaultSubobject<UWvInputEventComponent>(this, TEXT("WvInputEventComponent"));
	WvInputEventComponent->bAutoActivate = 1;

	MissionComponent = ObjectInitializer.CreateDefaultSubobject<UMissionComponent>(this, TEXT("MissionComponent"));
	MissionComponent->bAutoActivate = 1;

	bCanPossessWithoutAuthority = true;
}

void AWvPlayerController::BeginPlay()
{
	Super::BeginPlay();

	MissionComponent->BeginMissionDelegate.AddUniqueDynamic(this, &ThisClass::BeginMission_Callback);
	MissionComponent->RegisterMissionDelegate.AddUniqueDynamic(this, &ThisClass::RegisterMission_Callback);

	OnInputEventGameplayTagTrigger_UI.AddUniqueDynamic(this, &ThisClass::OnInputEventGameplayTagTrigger_UI_Callback);

	if (UBendsChoiceSubsystem* Choices = UBendsChoiceSubsystem::Get(this))
	{
		Choices->OnChoiceShown().AddUObject(this, &ThisClass::HandleChoiceShown);
		Choices->OnChoiceHidden().AddUObject(this, &ThisClass::HandleChoiceHidden);
	}
}

void AWvPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{

	if (MainUIStreamableHandle.IsValid())
	{
		MainUIStreamableHandle->CancelHandle();
		MainUIStreamableHandle.Reset();
	}

	if (VehicleUIStreamableHandle.IsValid())
	{
		VehicleUIStreamableHandle->CancelHandle();
		VehicleUIStreamableHandle.Reset();
	}

	if (MinimapStreamableHandle.IsValid())
	{
		MinimapStreamableHandle->CancelHandle();
		MinimapStreamableHandle.Reset();
	}

	Manager = nullptr;
	MinimapCaptureActor = nullptr;
	UMGManager, VehicleUIController = nullptr;

	MissionComponent->BeginMissionDelegate.RemoveDynamic(this, &ThisClass::BeginMission_Callback);
	MissionComponent->RegisterMissionDelegate.RemoveDynamic(this, &ThisClass::RegisterMission_Callback);

	OnInputEventGameplayTagTrigger_UI.RemoveDynamic(this, &ThisClass::OnInputEventGameplayTagTrigger_UI_Callback);

	if (APawn* ControlledPawn = GetPawn())
	{
		if (IAbilitySystemInterface* Interface = Cast<IAbilitySystemInterface>(ControlledPawn))
		{
			if (UWvAbilitySystemComponent* ASC = Cast<UWvAbilitySystemComponent>(Interface->GetAbilitySystemComponent()))
			{
				ASC->RemoveGameplayTag(TAG_Dialogue_State_Choice);
			}
		}
	}

	if (UDialogueSubsystem* Dialogue = GetDialogueSubsystem())
	{
		Dialogue->OnSceneStarted.RemoveDynamic(this, &ThisClass::OnDialogueSceneStarted_Callback);
		Dialogue->OnDialogueFinished.RemoveDynamic(this, &ThisClass::OnDialogueFinished_Callback);
	}

	if (UBendsChoiceSubsystem* Choices = UBendsChoiceSubsystem::Get(this))
	{
		Choices->OnChoiceShown().RemoveAll(this);
		Choices->OnChoiceHidden().RemoveAll(this);
	}

	Super::EndPlay(EndPlayReason);
}

void AWvPlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	if (!IsValid(InPawn))
	{
		return;
	}

	OverrideSquadID = FMath::Clamp(OverrideSquadID, 1, 255);
	auto PS = Cast<ABasePlayerState>(PlayerState);
	if (PS)
	{
		PS->SetSquadID(OverrideSquadID);
		PS->SetGenericTeamId(FGenericTeamId(OverrideSquadID));
	}

	if (IWvAbilityTargetInterface* TeamAgent = Cast<IWvAbilityTargetInterface>(InPawn))
	{
		TeamAgent->SetGenericTeamId(FGenericTeamId(OverrideSquadID));
	}

	if (!IsValid(Manager))
	{
		Manager = Cast<AWvPlayerCameraManager>(PlayerCameraManager);
	}


	if (InPawn->IsA(APlayerCharacter::StaticClass()))
	{
		PC = Cast<APlayerCharacter>(InPawn);
		OnDefaultPossess(InPawn);

		PC->FPSChangeDelegate.AddUniqueDynamic(this, &ThisClass::PawnFPSChange_Callback);
	}
	else if (InPawn->IsA(AWvWheeledVehiclePawn::StaticClass()))
	{
		VPC = Cast<AWvWheeledVehiclePawn>(InPawn);
		OnVehilcePossess(InPawn);
	}

#if false
	if (!IsValid(MinimapCaptureActor))
	{
		AsyncLoadMinimapActor(InPawn);
	}
	else
	{
		MinimapCaptureActor->Initializer(InPawn);
		AddMinimapHiddenActor(InPawn);
	}
#endif

}

void AWvPlayerController::OnUnPossess()
{
	if (VPC)
	{
		OnVehicleUnPossess();
	}

	if (PC)
	{
		OnDefaultUnPossess();

		PC->FPSChangeDelegate.RemoveDynamic(this, &ThisClass::PawnFPSChange_Callback);
	}

	PC = nullptr;
	VPC = nullptr;
	Super::OnUnPossess();
}

void AWvPlayerController::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (MinimapCaptureActor)
	{
		MinimapCaptureActor->UpdateCapture(DeltaTime);
	}
}


void AWvPlayerController::PostAbilitySystemInitialize(UAbilitySystemComponent* ASC)
{
	WvInputEventComponent->PostASCInitialize(ASC);

	UE_LOG(LogBaseCharacter, Log, TEXT("[%s] : created InputEventComponent"), *FString(__FUNCTION__));
}

bool AWvPlayerController::IsPawnInputKeyDisable() const
{
	const APawn* CurrentPawn = GetPawn();
	if (!IsValid(CurrentPawn))
	{
		return false;
	}

	const IWvKeyableTargetInterface* Interface = Cast<IWvKeyableTargetInterface>(GetPawn());
	if (Interface)
	{
		return Interface->IsInputKeyDisable();
	}
	return false;
}

void AWvPlayerController::SetPawnKeyInput(const bool bIsDisable)
{
	const APawn* CurrentPawn = GetPawn();
	if (!IsValid(CurrentPawn))
	{
		return;
	}

	IWvKeyableTargetInterface* Interface = Cast<IWvKeyableTargetInterface>(GetPawn());
	if (Interface)
	{
		if (bIsDisable)
		{
			Interface->SetKeyInputDisable();
		}
		else
		{
			Interface->SetKeyInputEnable();
		}

	}
}

void AWvPlayerController::InitInputSystem()
{
	Super::InitInputSystem();
	WvInputEventComponent->BindInputEvent(InputComponent.Get());
}

bool AWvPlayerController::InputKey(const FInputKeyEventArgs& Params)
{
	WvInputEventComponent->InputKey(Params);
	return Super::InputKey(Params);
}

void AWvPlayerController::SetInputModeType(const EWvInputMode NewInputMode)
{
	WvInputEventComponent->SetInputModeType(NewInputMode);
}

EWvInputMode AWvPlayerController::GetInputModeType() const
{
	return WvInputEventComponent->GetInputModeType();
}


#pragma region IWvAbilityTargetInterface
void AWvPlayerController::SetGenericTeamId(const FGenericTeamId& NewTeamID)
{
	UE_LOG(LogTemp, Error, TEXT("You can't set the team ID on a player controller (%s); it's driven by the associated player state"), *GetPathNameSafe(this));
}

FGenericTeamId AWvPlayerController::GetGenericTeamId() const
{
	if (const IWvAbilityTargetInterface* TeamAgent = Cast<IWvAbilityTargetInterface>(PlayerState))
	{
		return TeamAgent->GetGenericTeamId();
	}
	return FGenericTeamId::NoTeam;
}

FOnTeamIndexChangedDelegate* AWvPlayerController::GetOnTeamIndexChangedDelegate()
{
	return &OnTeamChangedDelegate;
}

void AWvPlayerController::OnReceiveKillTarget(AActor* Actor, const float Damage)
{
	UE_LOG(LogTemp, Warning, TEXT("Pawn is neutralized and AIPerception is stopped. => %s, Pawn => %s"), *FString(__FUNCTION__), *GetNameSafe(GetPawn()));
}

void AWvPlayerController::OnSendKillTarget(AActor* Actor, const float Damage)
{
}

void AWvPlayerController::Freeze()
{
}

void AWvPlayerController::UnFreeze()
{
}

bool AWvPlayerController::IsInBattled() const
{
	return UCharacterInstanceSubsystem::Get()->IsInBattleAny();
}
#pragma endregion


#pragma region Minimap
void AWvPlayerController::AsyncLoadMinimapActor(APawn* InPawn)
{

	if (!MinimapCaptureActorTemplate.IsNull())
	{

		FStreamableManager& StreamableManager = UWvGameInstance::GetStreamableManager();
		const FSoftObjectPath ObjectPath = MinimapCaptureActorTemplate.ToSoftObjectPath();
		MinimapStreamableHandle = StreamableManager.RequestAsyncLoad(ObjectPath, [this, InPawn]
		{
			this->OnMinimapLoadComplete(InPawn);
		});
	}
}

void AWvPlayerController::OnMinimapLoadComplete(APawn* InPawn)
{
	if (!MinimapStreamableHandle.Get())
	{
		return;
	}

	UObject* LoadedObj = MinimapStreamableHandle.Get()->GetLoadedAsset();
	if (LoadedObj)
	{
		UClass* ObjectClass = Cast<UClass>(LoadedObj);
		if (ObjectClass)
		{
			FActorSpawnParameters SpawnParams;
			SpawnParams.Owner = this;
			SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
			const FTransform Transform = InPawn->GetActorTransform();

			MinimapCaptureActor = GetWorld()->SpawnActor<AMinimapCaptureActor>(ObjectClass, Transform, SpawnParams);
			if (MinimapCaptureActor)
			{
				MinimapCaptureActor->Initializer(InPawn);
				AddMinimapHiddenActor(InPawn);
				MinimapStreamableHandle.Reset();
			}
		}
		else
		{
			UE_LOG(LogTemp, Error, TEXT("cast failed ObjectClass => [%s]"), *FString(__FUNCTION__));
		}
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("not valid LoadedObj => [%s]"), *FString(__FUNCTION__));
	}
}

void AWvPlayerController::AddMinimapHiddenActor(AActor* NewHiddenActor)
{
	if (MinimapCaptureActor)
	{
		MinimapCaptureActor->AddMinimapHiddenActor(NewHiddenActor);
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("nullptr MinimapCaptureActor async loading... => [%s]"), *FString(__FUNCTION__));
	}
}

void AWvPlayerController::RemoveMinimapHiddenActor(AActor* NewHiddenActor)
{
	if (MinimapCaptureActor)
	{
		MinimapCaptureActor->RemoveMinimapHiddenActor(NewHiddenActor);
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("nullptr MinimapCaptureActor async loading... => [%s]"), *FString(__FUNCTION__));
	}
}
#pragma endregion


#pragma region Possess
/// <summary>
/// async main ui load
/// </summary>
/// <param name="InPawn"></param>
void AWvPlayerController::OnDefaultPossess(APawn* InPawn)
{
	// @NOTE
	// MinimapはUMGManagerの子供になるのでUMGManagerが初期化済みの場合は非同期処理を行う必要がない。
	if (!UMGManagerTemplate.IsNull())
	{
		TWeakObjectPtr<APawn> WeakPawn(InPawn);
		FStreamableManager& StreamableManager = UWvGameInstance::GetStreamableManager();
		const FSoftObjectPath ObjectPath = UMGManagerTemplate.ToSoftObjectPath();
		MainUIStreamableHandle = StreamableManager.RequestAsyncLoad(ObjectPath, [this, WeakPawn]
		{
			if (APawn* LoadedPawn = WeakPawn.Get())
			{
				OnMainUILoadComplete(LoadedPawn);
			}
		});
	}

}

void AWvPlayerController::OnMainUILoadComplete(APawn* InPawn)
{
	if (!MainUIStreamableHandle.Get())
	{
		return;
	}

	UObject* LoadedObj = MainUIStreamableHandle.Get()->GetLoadedAsset();
	if (!LoadedObj)
	{
		return;
	}

	UClass* WidgetClass = Cast<UClass>(LoadedObj);
	if (WidgetClass)
	{
		UMGManager = Cast<UUMGManager>(CreateWidget<UUserWidget>(this, WidgetClass));
		if (IsValid(UMGManager))
		{
			UMGManager->Initializer(PC);
			UMGManager->AddToViewport((int32)EUMGLayerType::Default);

			// 選択肢の既定のウィジェットとして登録する（サブだけ別の見た目にするなら、設定の ChoiceWidgetClasses で指定する）
			if (UDialogueChoiceUISubsystem* ChoiceUI = UDialogueChoiceUISubsystem::Get(this))
			{
				ChoiceUI->RegisterWidget(FGameplayTag(), UMGManager->GetDialogueChoiceWidget());
			}

			BP_DefaultPossess(InPawn);
			MainUIStreamableHandle.Reset();
		}
	}
}

void AWvPlayerController::OnDefaultUnPossess()
{
	if (UMGManager)
	{
		UMGManager->VisibleCombatUI(false);
	}
	BP_DefaultUnPossess();
}

/// <summary>
/// async vehicle ui load
/// </summary>
/// <param name="InPawn"></param>
void AWvPlayerController::OnVehilcePossess(APawn* InPawn)
{
	if (!VehicleUIControllerTemplate.IsNull())
	{
		TWeakObjectPtr<APawn> WeakPawn(InPawn);
		FStreamableManager& StreamableManager = UWvGameInstance::GetStreamableManager();
		const FSoftObjectPath ObjectPath = VehicleUIControllerTemplate.ToSoftObjectPath();
		VehicleUIStreamableHandle = StreamableManager.RequestAsyncLoad(ObjectPath, [this, WeakPawn]
		{
			if (APawn* LoadedPawn = WeakPawn.Get())
			{
				OnVehilceUILoadComplete(LoadedPawn);
			}
		});
	}

}

void AWvPlayerController::OnVehilceUILoadComplete(APawn* InPawn)
{
	if (!VehicleUIStreamableHandle.Get())
	{
		return;
	}

	UObject* LoadedObj = VehicleUIStreamableHandle.Get()->GetLoadedAsset();
	if (!LoadedObj)
	{
		return;
	}

	UClass* WidgetClass = Cast<UClass>(LoadedObj);
	if (WidgetClass)
	{
		VehicleUIController = Cast<UVehicleUIController>(CreateWidget<UUserWidget>(this, WidgetClass));
		if (IsValid(VehicleUIController))
		{
			VehicleUIController->Initializer(VPC);
			VehicleUIController->AddToViewport((int32)EUMGLayerType::Vehicle);

			BP_VehilcePossess(InPawn);
			VehicleUIStreamableHandle.Reset();
		}
	}
}

void AWvPlayerController::OnVehicleUnPossess()
{
	if (VehicleUIController)
	{
		VehicleUIController->RemoveFromParent();
	}
	VehicleUIController = nullptr;
	BP_VehicleUnPossess();
}
#pragma endregion


class UWvInputEventComponent* AWvPlayerController::GetInputEventComponent() const
{
	return WvInputEventComponent;
}

class UMissionComponent* AWvPlayerController::GetMissionComponent() const
{
	return MissionComponent;
}

FVector AWvPlayerController::GetCameraForwardVector() const
{
	return Manager ? Manager->GetTransformComponent()->GetForwardVector() : FVector::ZeroVector;
}

void AWvPlayerController::RegisterMission_Callback(const int32 MissionIndex)
{
	if (IsValid(PC))
	{
		PC->NotifyRegisterMission(MissionIndex);
	}
}

void AWvPlayerController::BeginMission_Callback(const int32 MissionIndex)
{
	if (IsValid(PC))
	{
		PC->NotifyRegisterMission(MissionIndex);
	}
}

void AWvPlayerController::BeginQTEWithSetParameters(const float InTimer, const float InCount)
{
	if (IsValid(PC))
	{
		PC->GetQTEActionComponent()->SetParameters(InTimer, InCount);
		BeginQTE();
	}
}

void AWvPlayerController::BeginQTE()
{
	if (IsValid(PC))
	{
		EQTEType QTEType = EQTEType::None;
		if (PC->IsInBattled())
		{
			QTEType = EQTEType::Battle;
		}

		PC->GetQTEActionComponent()->Begin(QTEType);
	}
}

void AWvPlayerController::EndQTE()
{
	if (IsValid(PC))
	{
		PC->GetQTEActionComponent()->End();
	}
}

void AWvPlayerController::SetOverlayMenuOpen(const bool bIsNewOverlayMenuOpen)
{
	bIsOverlayMenuOpen = bIsNewOverlayMenuOpen;
}

bool AWvPlayerController::GetOverlayMenuOpen() const
{
	return bIsOverlayMenuOpen;
}

bool AWvPlayerController::IsFPSGameMode() const
{
	if (ABasePawn* BP = Cast<ABasePawn>(GetPawn()))
	{
		return BP->IsFPSControlMode();
	}

	return bIsFPSGameMode;
}


#pragma region BendsChoiceFunction
UDialogueSubsystem* AWvPlayerController::GetDialogueSubsystem() const
{
	UWorld* World = GetWorld();
	return World ? World->GetSubsystem<UDialogueSubsystem>() : nullptr;
}

bool AWvPlayerController::IsPawnDialogueChoiceMode() const
{
	if (!GetPawn())
	{
		return false;
	}

	IAbilitySystemInterface* Interface = Cast<IAbilitySystemInterface>(GetPawn());
	if (Interface)
	{
		if (UAbilitySystemComponent* ASC = Interface->GetAbilitySystemComponent())
		{
			return ASC->HasMatchingGameplayTag(TAG_Dialogue_State_Choice);
		}
	}

	return false;
}

void AWvPlayerController::BeginDialogue(UDialogueScene* Scene, const TArray<AActor*>& Participants)
{
	UDialogueSubsystem* Dialogue = GetDialogueSubsystem();
	if (!Dialogue || !IsValid(UMGManager))
	{
		return;
	}

	UDialogueChoiceWidget* Widget = UMGManager->GetDialogueChoiceWidget();
	if (!Widget)
	{
		return;
	}

	if (APawn* ControlledPawn = GetPawn())
	{
		IAbilitySystemInterface* Interface = Cast<IAbilitySystemInterface>(ControlledPawn);
		if (Interface)
		{
			if (UWvAbilitySystemComponent* ASC = Cast<UWvAbilitySystemComponent>(Interface->GetAbilitySystemComponent()))
			{
				ASC->AddGameplayTag(TAG_Dialogue_State_Choice);
			}
		}
	}

	Dialogue->OnSceneStarted.AddUniqueDynamic(this, &ThisClass::OnDialogueSceneStarted_Callback);
	Dialogue->OnDialogueFinished.AddUniqueDynamic(this, &ThisClass::OnDialogueFinished_Callback);
	Dialogue->StartDialogue(Scene, Participants);
}

void AWvPlayerController::EndDialogue()
{
	if (UDialogueSubsystem* Dialogue = GetDialogueSubsystem())
	{
		Dialogue->StopDialogue();
	}
}

void AWvPlayerController::OnInputEventGameplayTagTrigger_UI_Callback(const FGameplayTag Tag, const bool bIsPress)
{
	if (IsPawnDialogueChoiceMode())
	{
		DialogueChoiceUI_Callback(Tag, bIsPress);
		return;
	}
}

void AWvPlayerController::DialogueChoiceUI_Callback(const FGameplayTag& Tag, const bool bIsPress)
{
	const UDialogueChoiceUISubsystem* ChoiceUI = UDialogueChoiceUISubsystem::Get(this);
	UDialogueChoiceWidget* Widget = ChoiceUI ? ChoiceUI->GetActiveWidget() : nullptr;

	// 決定は、押下と離上の両方を受ける（長押し）
	if (Tag == TAG_Dialogue_Input_Confirm)
	{
		if (Widget)
		{
			if (bIsPress)
			{
				Widget->BeginConfirmHold();
			}
			else
			{
				Widget->EndConfirmHold();
			}
		}
		return;
	}

	if (!bIsPress)
	{
		return;
	}

	if (Tag == TAG_Dialogue_Input_Skip)
	{
		if (UDialogueSubsystem* Dialogue = GetDialogueSubsystem(); Dialogue && Dialogue->IsInDialogue())
		{
			Dialogue->SkipCurrentNode();
		}
		return;
	}

	if (!Widget)
	{
		return;
	}

	if (Tag == TAG_Dialogue_Input_Up)
	{
		Widget->HighlightSlot(EBendsChoiceSlot::Up);
	}
	else if (Tag == TAG_Dialogue_Input_Down)
	{
		Widget->HighlightSlot(EBendsChoiceSlot::Down);
	}
	else if (Tag == TAG_Dialogue_Input_Left)
	{
		Widget->HighlightSlot(EBendsChoiceSlot::Left);
	}
	else if (Tag == TAG_Dialogue_Input_Right)
	{
		Widget->HighlightSlot(EBendsChoiceSlot::Right);
	}
}

void AWvPlayerController::OnDialogueSceneStarted_Callback(const UDialogueScene* Scene)
{
	SetInputModeType(EWvInputMode::UIOnly);
	SetPawnKeyInput(true);

	if (IsValid(UMGManager))
	{
		UMGManager->VisibleCombatUI(false);
		UMGManager->VisibleDialogChoiceWidget(true);
	}
}

void AWvPlayerController::OnDialogueFinished_Callback()
{
	SetInputModeType(EWvInputMode::GameOnly);
	SetPawnKeyInput(false);

	if (APawn* ControlledPawn = GetPawn())
	{
		if (IAbilitySystemInterface* Interface = Cast<IAbilitySystemInterface>(ControlledPawn))
		{
			if (UWvAbilitySystemComponent* ASC = Cast<UWvAbilitySystemComponent>(Interface->GetAbilitySystemComponent()))
			{
				ASC->RemoveGameplayTag(TAG_Dialogue_State_Choice);
			}
		}
	}

	if (IsValid(UMGManager))
	{
		UMGManager->VisibleDialogChoiceWidget(false);
		UMGManager->VisibleCombatUI(true);
	}

	if (UDialogueSubsystem* Dialogue = GetDialogueSubsystem())
	{
		Dialogue->OnSceneStarted.RemoveDynamic(this, &ThisClass::OnDialogueSceneStarted_Callback);
		Dialogue->OnDialogueFinished.RemoveDynamic(this, &ThisClass::OnDialogueFinished_Callback);
	}
}
#pragma endregion


void AWvPlayerController::PawnFPSChange_Callback(const bool bIsFPSEnable)
{
	if (IsValid(UMGManager))
	{
		// fpsの場合は非表示
		UMGManager->VisibleCombatUI(!bIsFPSEnable);
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("[%s] : not valie UMGManager"), ANSI_TO_TCHAR(__FUNCTION__));
	}
}


void AWvPlayerController::HandleChoiceShown(const FBendsChoiceRequest& Request)
{
	SetChoiceStateTag(true);

	// 会話アセットの中なら、入力の切り替えは会話の側（OnDialogueSceneStarted）で済んでいる
	const UDialogueSubsystem* Dialogue = GetDialogueSubsystem();
	if (!Dialogue || !Dialogue->IsInDialogue())
	{
		SetInputModeType(EWvInputMode::UIOnly);
		SetPawnKeyInput(true);
	}
}

void AWvPlayerController::HandleChoiceHidden()
{
	SetChoiceStateTag(false);

	const UDialogueSubsystem* Dialogue = GetDialogueSubsystem();
	if (!Dialogue || !Dialogue->IsInDialogue())
	{
		SetInputModeType(EWvInputMode::GameOnly);
		SetPawnKeyInput(false);
	}
}

void AWvPlayerController::SetChoiceStateTag(bool bEnable) const
{
	APawn* ControlledPawn = GetPawn();
	IAbilitySystemInterface* Interface = Cast<IAbilitySystemInterface>(ControlledPawn);
	UWvAbilitySystemComponent* ASC = Interface ? Cast<UWvAbilitySystemComponent>(Interface->GetAbilitySystemComponent()) : nullptr;
	if (!ASC)
	{
		return;
	}

	if (bEnable)
	{
		ASC->AddGameplayTag(TAG_Dialogue_State_Choice);
	}
	else
	{
		ASC->RemoveGameplayTag(TAG_Dialogue_State_Choice);
	}
}

