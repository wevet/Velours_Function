// Copyright 2022 wevet works All Rights Reserved.

#include "Beat/BendsPresentationSubsystem.h"
#include "BendsCore.h"
#include "BendsCoreSettings.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(BendsPresentationSubsystem)

namespace BendsPresentation
{
	const FName HoldReason_Presentation(TEXT("Presentation"));
}

UBendsPresentationSubsystem* UBendsPresentationSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	return World ? World->GetSubsystem<UBendsPresentationSubsystem>() : nullptr;
}

void UBendsPresentationSubsystem::Deinitialize()
{
	HoldReasons.Reset();
	PresentationChanged.Clear();
	WorldHoldChanged.Clear();
	Super::Deinitialize();
}

bool UBendsPresentationSubsystem::IsBlackView(const FGameplayTag& View) const
{
	const FGameplayTag& Black = GetDefault<UBendsCoreSettings>()->BlackView;
	return View.IsValid() && Black.IsValid() && View.MatchesTagExact(Black);
}

bool UBendsPresentationSubsystem::IsCinematicView(const FGameplayTag& View) const
{
	const FGameplayTag& Cinematic = GetDefault<UBendsCoreSettings>()->CinematicView;
	return View.IsValid() && Cinematic.IsValid() && View.MatchesTagExact(Cinematic);
}

void UBendsPresentationSubsystem::ApplyBeat(const FGameplayTag& View, EBendsBeatInput Input, EBendsBeatUI UI, float FadeTime)
{
	FBendsPresentationState NewState = State;
	if (View.IsValid())
	{
		NewState.View = View;
	}
	if (Input != EBendsBeatInput::Keep)
	{
		NewState.Input = Input;
	}
	if (UI != EBendsBeatUI::Keep)
	{
		NewState.UI = UI;
	}
	ApplyState(NewState, FadeTime);
}

void UBendsPresentationSubsystem::ApplyState(const FBendsPresentationState& NewState, float FadeTime)
{
	if (NewState == State)
	{
		return;   // 同じ状態が続く行では何もしない（暗転の行が続いてもフェードし直さない）
	}

	const float FadeSeconds = FadeTime >= 0.f ? FadeTime : GetDefault<UBendsCoreSettings>()->DefaultFadeTime;
	const FBendsPresentationState OldState = State;
	State = NewState;

	// 暗転の出入り
	const bool bWasBlack = IsBlackView(OldState.View);
	const bool bIsBlack = IsBlackView(State.View);
	if (bWasBlack != bIsBlack)
	{
		Fade(bIsBlack, FadeSeconds);
	}

	// ウィジェットの操作
	if (OldState.UI != State.UI)
	{
		ApplyUIInput(State.UI);
	}

	// 暗転とカットシーンの間は、世界を止める
	if (bIsBlack || IsCinematicView(State.View))
	{
		HoldWorld(BendsPresentation::HoldReason_Presentation);
	}
	else
	{
		ReleaseWorld(BendsPresentation::HoldReason_Presentation);
	}

	UE_LOG(LogBends, Log, TEXT("[Presentation] View %s -> %s, Input %d -> %d, UI %d -> %d"),
		*OldState.View.ToString(), *State.View.ToString(),
		(int32)OldState.Input, (int32)State.Input, (int32)OldState.UI, (int32)State.UI);

	PresentationChanged.Broadcast(OldState, State);
}

void UBendsPresentationSubsystem::HoldWorld(FName Reason)
{
	const bool bWasHeld = IsWorldHeld();
	HoldReasons.Add(Reason);
	if (!bWasHeld)
	{
		UE_LOG(LogBends, Log, TEXT("[Presentation] World held (%s)"), *Reason.ToString());
		WorldHoldChanged.Broadcast(true);
	}
}

void UBendsPresentationSubsystem::ReleaseWorld(FName Reason)
{
	if (HoldReasons.Remove(Reason) > 0 && !IsWorldHeld())
	{
		UE_LOG(LogBends, Log, TEXT("[Presentation] World released (%s)"), *Reason.ToString());
		WorldHoldChanged.Broadcast(false);
	}
}

APlayerController* UBendsPresentationSubsystem::GetLocalPlayerController() const
{
	return UGameplayStatics::GetPlayerController(this, 0);
}

void UBendsPresentationSubsystem::Fade(bool bToBlack, float FadeTime) const
{
	const APlayerController* PC = GetLocalPlayerController();
	APlayerCameraManager* CameraManager = PC ? PC->PlayerCameraManager : nullptr;
	if (!CameraManager)
	{
		return;
	}

	if (bToBlack)
	{
		// 黒のまま保持する
		CameraManager->StartCameraFade(0.f, 1.f, FadeTime, FLinearColor::Black, false, true);
	}
	else
	{
		CameraManager->StartCameraFade(1.f, 0.f, FadeTime, FLinearColor::Black, false, false);
	}
}

void UBendsPresentationSubsystem::ApplyUIInput(EBendsBeatUI UI) const
{
	APlayerController* PC = GetLocalPlayerController();
	if (!PC)
	{
		return;
	}

	switch (UI)
	{
	case EBendsBeatUI::Off:
	{
		PC->SetInputMode(FInputModeGameOnly());
		PC->SetShowMouseCursor(false);
		break;
	}
	case EBendsBeatUI::Allow:
	{
		FInputModeGameAndUI Mode;
		Mode.SetLockMouseToViewportBehavior(EMouseLockMode::LockAlways);
		Mode.SetHideCursorDuringCapture(false);
		PC->SetInputMode(Mode);
		PC->SetShowMouseCursor(true);
		break;
	}
	case EBendsBeatUI::Only:
	{
		FInputModeUIOnly Mode;
		Mode.SetLockMouseToViewportBehavior(EMouseLockMode::LockAlways);
		PC->SetInputMode(Mode);
		PC->SetShowMouseCursor(true);
		break;
	}
	default:
		break;
	}
}

