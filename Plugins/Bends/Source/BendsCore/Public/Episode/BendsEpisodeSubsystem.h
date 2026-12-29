// Copyright 2022 wevet works All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "GameplayTagContainer.h"
#include "Progress/BendsProgressTypes.h"
#include "Beat/BendsPresentationSubsystem.h"
#include "BendsEpisodeSubsystem.generated.h"

class UBendsEpisodeRule;
class UBendsEpisodeDefinition;

/** ルールが終わった理由 */
enum class EBendsEpisodeResult : uint8
{
	Completed,	// 完了
	Suspended,	// サブのパートの区切り
	Aborted,	// サブを途中でやめた
	Replaced,	// 本筋が別の本筋に置き換えられた
};

DECLARE_MULTICAST_DELEGATE_OneParam(FBendsEpisodeStartedEvent, UBendsEpisodeRule* /*Rule*/);
DECLARE_MULTICAST_DELEGATE_TwoParams(FBendsEpisodeFinishedEvent, UBendsEpisodeRule* /*Rule*/, EBendsEpisodeResult /*Result*/);

/**
 * エピソードを動かすサブシステム。GameMode とは独立している。
 * 本筋のルールを 1 つ、遊んでいるサブのルールを 0 か 1 つ持つ。動くのはどちらか 1 つ（サブの間、本筋は止まる）。
 * 途中のサブ（Held）は、ルールを持たず、UBendsProgressSubsystem の記録だけが残る。
 *
 * ワールドを開いたら、URL の ?Episode=、本筋の予約、続きから、設定の DefaultEpisode の順で本筋を決めて始める。
 * 続きからのとき、保存したときにサブを遊んでいたら、そのサブも続きから始める。
 */
UCLASS()
class BENDSCORE_API UBendsEpisodeSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static UBendsEpisodeSubsystem* Get(const UObject* WorldContext);

	// 今動いているルール（サブを遊んでいればサブ、そうでなければ本筋）
	template <typename T = UBendsEpisodeRule>
	static T* FindActiveRule(const UObject* WorldContext)
	{
		const UBendsEpisodeSubsystem* Subsystem = Get(WorldContext);
		return Subsystem ? Cast<T>(Subsystem->GetActiveRule()) : nullptr;
	}

	// 本筋を始める（ワールドを開いたとき、次のエピソードへ進むとき）。途中のサブの記録には触れない
	UBendsEpisodeRule* StartEpisode(const UBendsEpisodeDefinition* Definition);

	// サブを始める（途中なら続きから）。本筋は今の行をチェックポイントにして止まる
	UBendsEpisodeRule* StartSubEpisode(const UBendsEpisodeDefinition* Definition);

	// 遊んでいるサブを、完了にせずにやめる
	void AbortSubEpisode();

	// サブの状態（Locked、Available、Playing、Held、Completed）
	EBendsEpisodeState GetEpisodeState(const UBendsEpisodeDefinition* Definition) const;
	bool CanStartSubEpisode(const UBendsEpisodeDefinition* Definition) const;

	UBendsEpisodeRule* GetMainRule() const { return MainRule; }
	UBendsEpisodeRule* GetPlayingSubRule() const { return PlayingSubRule; }
	UBendsEpisodeRule* GetActiveRule() const { return PlayingSubRule ? PlayingSubRule.Get() : MainRule.Get(); }
	bool IsPlayingSubEpisode() const { return PlayingSubRule != nullptr; }

	FBendsEpisodeStartedEvent& OnEpisodeStarted() { return EpisodeStarted; }
	FBendsEpisodeFinishedEvent& OnEpisodeFinished() { return EpisodeFinished; }

	// UWorldSubsystem
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	static AActor* FindStartSpot(UWorld* World);

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void AutoStart();
	// bConsume：本筋の予約を使ったら消す（AutoStart）。false なら見るだけ（GameMode の出す場所）
	const UBendsEpisodeDefinition* ResolveStartEpisode(bool bConsume) const;

	bool AreRequirementsMet(const UBendsEpisodeDefinition* Definition) const;
	bool IsOriginBusy(const UBendsEpisodeDefinition* Definition) const;

	UBendsEpisodeRule* CreateRule(const UBendsEpisodeDefinition* Definition, bool bSubEpisode);
	void StartSubInternal(const UBendsEpisodeDefinition* Definition, bool bApplyStartWindow);

	// 始めたい時間帯の外なら、世界の時刻を進めてから始める
	void BeginRule(UBendsEpisodeRule* Rule, bool bApplyStartWindow);
	void HandleTimeSkipFinished();

	void HandleRuleEnded(bool bCompleted, UBendsEpisodeRule* Rule);
	void HandleRuleSuspended(UBendsEpisodeRule* Rule);
	void FinishRuleNextTick(UBendsEpisodeRule* Rule, EBendsEpisodeResult Result);
	void FinishRule(UBendsEpisodeRule* Rule, EBendsEpisodeResult Result);
	void ShutdownAll();

	UPROPERTY(Transient)
	TObjectPtr<UBendsEpisodeRule> MainRule;

	UPROPERTY(Transient)
	TObjectPtr<UBendsEpisodeRule> PlayingSubRule;

	// 時刻を進めている間、始めるのを待っているルール
	UPROPERTY(Transient)
	TObjectPtr<UBendsEpisodeRule> PendingBeginRule;

	// 時刻を進めている間は操作を止める。終わったら戻す
	FBendsPresentationState SkipPresentation;
	bool bSkipInputLocked = false;

	FBendsEpisodeStartedEvent EpisodeStarted;
	FBendsEpisodeFinishedEvent EpisodeFinished;
};

