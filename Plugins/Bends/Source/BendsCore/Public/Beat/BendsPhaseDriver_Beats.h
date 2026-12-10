// Copyright 2022 wevet works All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Episode/Driver/BendsPhaseDriver.h"
#include "Beat/BendsPresentationSubsystem.h"
#include "BendsPhaseDriver_Beats.generated.h"

class UBendsBeatEpisodeRule;
class FBendsBeatScript;
struct FBendsBeat;
struct FBendsTriggerContext;

/**
 * 進行の表のセクション 1 つを実行するドライバー。
 *
 * 行に入る：チェックポイント → FlagsEnter → 演出 → 時計 → States → Actions
 * 待つ    ：Advance（Time、Condition、Objective、Trigger。台詞、カットシーン、選択肢は外から終わらせる）
 * 行を出る：FlagsExit → 次の行（Branch → Next → Order）
 * 次の行が別のセクションなら、ルールに渡す（次のドライバーがその行から始める）。
 */
UCLASS()
class BENDSCORE_API UBendsPhaseDriver_Beats : public UBendsPhaseDriver
{
	GENERATED_BODY()

public:
	UBendsPhaseDriver_Beats();

	virtual FName GetCurrentBeat() const override;
	const FBendsBeat* GetCurrentBeatData() const;
	float GetTimeInBeat() const { return TimeInBeat; }

	// 目標の通知（ルールの NotifyObjective から）。数えたら true
	bool NotifyObjective(const FGameplayTag& Objective);

	// 今の行を外から終わらせる（台詞の終わり、カットシーンの終わり、選択肢。3-2、3-3 で使う）
	// NextOverride を指定すると、その行へ進む（選択肢の Next）
	void CompleteCurrentBeat(FName NextOverride = NAME_None);

protected:
	virtual void OnBegin() override;
	virtual void OnEnd() override;
	virtual void OnTick(float DeltaTime) override;
	virtual void OnPause() override;
	virtual void OnResume() override;

private:
	UBendsBeatEpisodeRule* GetBeatRule() const;
	const FBendsBeatScript* GetScript() const;

	void EnterBeat(int32 Index, bool bAlreadyEntered);
	void ExitBeat(FName NextOverride);
	void GoTo(FName Next);
	void TryAdvance();
	bool IsAdvanceSatisfied() const;

	void ApplyPresentation(const FBendsBeat& Beat) const;
	void ApplyClock(const FBendsBeat& Beat) const;

	// アクションを実行する。パートを区切った（Suspend）ときは false（行の処理を続けない）
	bool RunActions(const FBendsBeat& Beat);
	bool SuspendHere(const FBendsBeat& Beat);

	void HandleTrigger(const FGameplayTag& Trigger, const FBendsTriggerContext& Context);
	bool CountCompleteTerm(const FGameplayTag& Tag, FName Target);

	int32 CurrentIndex = INDEX_NONE;
	float TimeInBeat = 0.f;
	TArray<int32> TermCounts;

	// 外から終わらせたとき
	bool bExternalDone = false;
	FName ExternalNext;

	// 行を出ている途中か（二重に出ないように）
	bool bExiting = false;

	// 時間のかからない行（Branch など）が続いたときの数。回りっぱなしを防ぐ
	int32 ChainDepth = 0;

	FDelegateHandle TriggerHandle;

	// 止まったときの演出。戻ったときにかけ直す
	FBendsPresentationState PausedPresentation;
	bool bHasPausedPresentation = false;
};

