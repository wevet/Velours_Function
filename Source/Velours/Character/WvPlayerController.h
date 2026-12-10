// Copyright 2022 wevet works All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Component/WvInputEventComponent.h"
#include "Mission/MissionComponent.h"
#include "WvPlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "Interface/WvAbilityTargetInterface.h"
#include "Engine/StreamableManager.h"
#include "WvPlayerController.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FInputEventGameplayTagDelegate, FGameplayTag, GameplayTag, bool, IsPressed);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FPluralInputEventTriggerDelegate, FGameplayTag, GameplayTag, bool, IsPressed);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FInputEventGameplayTagExtendDelegate, FString, GameplayTagWithExtend, bool, IsPressed);

class APlayerCharacter;
class AWvWheeledVehiclePawn;
class AMinimapCaptureActor;
class UUMGManager;
class UVehicleUIController;
class UDialogueScene;
class UDialogueSubsystem;
struct FBendsChoiceRequest;

/**
 *
 */
UCLASS()
class VELOURS_API AWvPlayerController : public APlayerController, public IWvAbilityTargetInterface
{
	GENERATED_BODY()

public:
	AWvPlayerController(const FObjectInitializer& ObjectInitializer);
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaTime) override;

	//~IWvAbilityTargetInterface interface
	virtual void SetGenericTeamId(const FGenericTeamId& NewTeamID) override;
	virtual FGenericTeamId GetGenericTeamId() const override;
	virtual FOnTeamIndexChangedDelegate* GetOnTeamIndexChangedDelegate() override;
	virtual void OnReceiveKillTarget(AActor* Actor, const float Damage) override;
	virtual void OnSendKillTarget(AActor* Actor, const float Damage) override;
	virtual bool IsInBattled() const override;
	virtual void Freeze() override;
	virtual void UnFreeze() override;
	//~End of IWvAbilityTargetInterface interface

protected:
	virtual void BeginPlay() override;
	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;
	virtual void InitInputSystem() override;
	virtual bool InputKey(const FInputKeyEventArgs& Params) override;

public:
	void PostAbilitySystemInitialize(UAbilitySystemComponent* ASC);
	void SetInputModeType(const EWvInputMode NewInputMode);
	EWvInputMode GetInputModeType() const;

	void OnDefaultPossess(APawn* InPawn);
	void OnDefaultUnPossess();

	void OnVehilcePossess(APawn* InPawn);
	void OnVehicleUnPossess();

	void BeginQTEWithSetParameters(const float InTimer, const float InCount);
	void BeginQTE();
	void EndQTE();

	FVector GetCameraForwardVector() const;

	UWvInputEventComponent* GetInputEventComponent() const;
	UMissionComponent* GetMissionComponent() const;


	void AddMinimapHiddenActor(AActor* NewHiddenActor);
	void RemoveMinimapHiddenActor(AActor* NewHiddenActor);

	bool IsPawnInputKeyDisable() const;
	void SetPawnKeyInput(const bool bIsDisable);


public:
	// All keys pressed will be notified
	UPROPERTY(BlueprintAssignable)
	FInputEventGameplayTagDelegate OnInputEventGameplayTagTrigger_All;

	// In-game button press event notification
	UPROPERTY(BlueprintAssignable)
	FInputEventGameplayTagDelegate OnInputEventGameplayTagTrigger_Game;

	// Event notification when the UI button is pressed
	UPROPERTY(BlueprintAssignable)
	FInputEventGameplayTagDelegate OnInputEventGameplayTagTrigger_UI;

	UPROPERTY(BlueprintAssignable)
	FPluralInputEventTriggerDelegate OnPluralInputEventTrigger;

	UPROPERTY(BlueprintAssignable)
	FPluralInputEventTriggerDelegate OnHoldingInputEventTrigger;

	UPROPERTY(BlueprintAssignable)
	FPluralInputEventTriggerDelegate OnDoubleClickInputEventTrigger;

	UPROPERTY(BlueprintAssignable)
	FInputEventGameplayTagExtendDelegate InputEventGameplayTagExtendDelegate_All;

public:
	UFUNCTION(BlueprintCallable, Category = "PlayerController|UI")
	void SetOverlayMenuOpen(const bool bIsNewOverlayMenuOpen);

	UFUNCTION(BlueprintCallable, Category = "PlayerController|UI")
	bool GetOverlayMenuOpen() const;

	UFUNCTION(BlueprintCallable, Category = "PlayerController|System")
	bool IsFPSGameMode() const;

	UFUNCTION(BlueprintCallable, Category = "PlayerController|System")
	bool IsPawnDialogueChoiceMode() const;

	UDialogueSubsystem* GetDialogueSubsystem() const;
	void BeginDialogue(UDialogueScene* Scene, const TArray<AActor*>& Participants);
	void EndDialogue();

	// 選択肢の仕組みからの通知（会話アセットでも進行の表でも）
	void HandleChoiceShown(const FBendsChoiceRequest& Request);
	void HandleChoiceHidden();
	void SetChoiceStateTag(bool bEnable) const;


protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Component, meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class UWvInputEventComponent> WvInputEventComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Component, meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class UMissionComponent> MissionComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PlayerController|Config")
	int32 OverrideSquadID = 1;


protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "PlayerController|Config")
	TSoftClassPtr<class UUMGManager> UMGManagerTemplate;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "PlayerController|Config")
	TSoftClassPtr<class UVehicleUIController> VehicleUIControllerTemplate;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "PlayerController|Config")
	TSoftClassPtr<class UDialogueChoiceWidget> DialogueChoiceWidgetTemplate;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "PlayerController|Config")
	TSoftClassPtr<class AMinimapCaptureActor> MinimapCaptureActorTemplate;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "PlayerController|Config")
	bool bIsFPSGameMode{ false };

	UPROPERTY()
	bool bIsOverlayMenuOpen{ false };

protected:
	UFUNCTION(BlueprintImplementableEvent, BlueprintCallable, Category = "Vehicle")
	void BP_DefaultPossess(APawn* InPawn);

	UFUNCTION(BlueprintImplementableEvent, BlueprintCallable, Category = "Vehicle")
	void BP_DefaultUnPossess();

	UFUNCTION(BlueprintImplementableEvent, BlueprintCallable, Category = "Vehicle")
	void BP_VehilcePossess(APawn* InPawn);

	UFUNCTION(BlueprintImplementableEvent, BlueprintCallable, Category = "Vehicle")
	void BP_VehicleUnPossess();


private:
	UFUNCTION()
	void RegisterMission_Callback(const int32 MissionIndex);

	UFUNCTION()
	void BeginMission_Callback(const int32 MissionIndex);

	UFUNCTION()
	void OnInputEventGameplayTagTrigger_UI_Callback(const FGameplayTag Tag, const bool bIsPress);

	void DialogueChoiceUI_Callback(const FGameplayTag& Tag, const bool bIsPress);

	UFUNCTION()
	void OnDialogueSceneStarted_Callback(const UDialogueScene* Scene);

	UFUNCTION()
	void OnDialogueFinished_Callback();

	void OnMainUILoadComplete(APawn* InPawn);
	void OnVehilceUILoadComplete(APawn* InPawn);


	void AsyncLoadMinimapActor(APawn* InPawn);
	void OnMinimapLoadComplete(APawn* InPawn);

	UFUNCTION()
	void PawnFPSChange_Callback(const bool bIsFPSEnable);

private:
	UPROPERTY()
	TObjectPtr<class APlayerCharacter> PC;

	UPROPERTY()
	TObjectPtr<class AWvWheeledVehiclePawn> VPC;

	UPROPERTY()
	TObjectPtr<class UUMGManager> UMGManager;

	UPROPERTY()
	TObjectPtr<class UVehicleUIController> VehicleUIController;

	UPROPERTY()
	TObjectPtr<class AWvPlayerCameraManager> Manager;

	UPROPERTY()
	TObjectPtr<class AMinimapCaptureActor> MinimapCaptureActor;

	UPROPERTY()
	FOnTeamIndexChangedDelegate OnTeamChangedDelegate;


	TSharedPtr<FStreamableHandle>  VehicleUIStreamableHandle;
	TSharedPtr<FStreamableHandle>  MainUIStreamableHandle;
	TSharedPtr<FStreamableHandle>  MinimapStreamableHandle;


};

