// Copyright 2022 wevet works All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "GameplayTagContainer.h"
#include "Beat/BendsBeatTypes.h"
#include "BendsPresentationSubsystem.generated.h"

class APlayerController;

/** 画面、ゲームの操作、ウィジェットの操作の状態 */
struct FBendsPresentationState
{
	FGameplayTag View;
	EBendsBeatInput Input = EBendsBeatInput::Full;
	EBendsBeatUI UI = EBendsBeatUI::Off;

	bool operator==(const FBendsPresentationState& Other) const
	{
		return View == Other.View && Input == Other.Input && UI == Other.UI;
	}
	bool operator!=(const FBendsPresentationState& Other) const { return !(*this == Other); }
};

DECLARE_MULTICAST_DELEGATE_TwoParams(FBendsPresentationChanged, const FBendsPresentationState& /*Old*/, const FBendsPresentationState& /*New*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FBendsWorldHoldChanged, bool /*bHeld*/);

/**
 * Manages the state of the screen (View), game controls (Input), and widget controls (UI).
 *
 * Tasks to be performed by the plugin:
 * - Fade-to-black
 * - Widget controls (input mode and cursor)
 * - Pause the world between the fade-to-black and the cutscene (OnWorldHoldChanged)
 *
 * Tasks to be performed by the game (in response to *OnPresentationChanged*):
 * - Restricting character movement, switching camera modes (FPS, Vehicle, etc.)
 * - Pausing AI, pausing time of day and weather (in response to *OnWorldHoldChanged*)
 */
UCLASS()
class BENDSCORE_API UBendsPresentationSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static UBendsPresentationSubsystem* Get(const UObject* WorldContext);

	// 行の状態を反映する（無効な View と Keep は、前のまま）。FadeTime が負なら設定の値を使う
	void ApplyBeat(const FGameplayTag& View, EBendsBeatInput Input, EBendsBeatUI UI, float FadeTime = -1.f);

	// 状態を直接変える（行以外から：手帳を開くなど）
	void ApplyState(const FBendsPresentationState& NewState, float FadeTime = -1.f);

	const FBendsPresentationState& GetState() const { return State; }

	// 世界を止める・戻す（理由ごと。全部の理由がなくなるまで止まったまま）
	void HoldWorld(FName Reason);
	void ReleaseWorld(FName Reason);
	bool IsWorldHeld() const { return HoldReasons.Num() > 0; }

	bool IsBlackView(const FGameplayTag& View) const;
	bool IsCinematicView(const FGameplayTag& View) const;

	FBendsPresentationChanged& OnPresentationChanged() { return PresentationChanged; }
	FBendsWorldHoldChanged& OnWorldHoldChanged() { return WorldHoldChanged; }

protected:
	virtual void Deinitialize() override;

private:
	void Fade(bool bToBlack, float FadeTime) const;
	void ApplyUIInput(EBendsBeatUI UI) const;
	APlayerController* GetLocalPlayerController() const;

	FBendsPresentationState State;
	TSet<FName> HoldReasons;

	FBendsPresentationChanged PresentationChanged;
	FBendsWorldHoldChanged WorldHoldChanged;
};

