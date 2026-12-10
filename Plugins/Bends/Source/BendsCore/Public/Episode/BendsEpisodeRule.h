// Copyright 2022 wevet works All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Tickable.h"
#include "GameplayTagContainer.h"
#include "Game/BendsViewMode.h"
#include "Episode/BendsSectionId.h"
#include "BendsEpisodeRule.generated.h"

class UBendsEpisodeDefinition;
class UBendsProgressSubsystem;
class UBendsPhaseDriver;
class UBendsOperationClock;
class AController;
struct FBendsClockEvent;
struct FBendsClockSpeed;

DECLARE_MULTICAST_DELEGATE_TwoParams(FBendsSectionChangedEvent, const FBendsSectionId& /*OldSection*/, const FBendsSectionId& /*NewSection*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FBendsEpisodeEndedEvent, bool /*bCompleted*/);
DECLARE_MULTICAST_DELEGATE(FBendsEpisodeSuspendedEvent);

/** セクションの登録内容。UPROPERTY は GC にドライバーを守らせるため */
USTRUCT()
struct FBendsSectionEntry
{
	GENERATED_BODY()

	UPROPERTY()
	FBendsSectionId Section;

	UPROPERTY()
	TObjectPtr<UBendsPhaseDriver> Driver = nullptr;

	// このセクションに入ったときにチェックポイントを書く（行の Checkpoint とは別。セクションの最初から再開する）
	UPROPERTY()
	bool bCheckpoint = false;
};

struct FBendsTriggerContext
{
	AActor* Instigator = nullptr;	// 操作したポーンなど
	AActor* Target = nullptr;		// インタラクト対象など
	FName TargetName;				// 対象の名前（Complete の Pickup:Pills の Pills）。None なら名前なし
	EBendsViewMode ViewMode = EBendsViewMode::FirstPerson;
};

DECLARE_MULTICAST_DELEGATE_TwoParams(FBendsTriggerEvent, const FGameplayTag& /*Trigger*/, const FBendsTriggerContext& /*Context*/);

/**
 * 1 つのエピソードの進行を管理するルールの基底。UBendsEpisodeSubsystem が作る。
 * セクション（Start、Phase1〜N、End）の並び、遷移、チェックポイント、フラグの窓口を持つ。
 * 各セクションの終わり方はドライバー（UBendsPhaseDriver）に任せ、
 * 派生クラスは BuildSections でセクションとドライバーを登録する。
 *
 * 本筋：チェックポイントは本筋の記録に書く。サブが始まると止まる（今の行をチェックポイントにする）
 * サブ：チェックポイントはサブの記録に書く。SuspendEpisode でパートを区切れる
 */
UCLASS(Abstract)
class BENDSCORE_API UBendsEpisodeRule : public UObject, public FTickableGameObject
{
	GENERATED_BODY()

public:
	// サブシステムから呼ぶ。SetDefinition → SetSubEpisode → Initialize → BeginEpisode の順
	void SetDefinition(const UBendsEpisodeDefinition* InDefinition);
	void SetSubEpisode(bool bInSubEpisode) { bSubEpisode = bInSubEpisode; }
	virtual void Initialize();
	virtual void BeginEpisode();
	virtual void Shutdown();

	// 本筋：サブが始まったときに止め、終わったときに再開する
	void PauseEpisode();
	void ResumeEpisode();

	// サブ：パートを区切る。次に遊ぶときに Section の Beat から始める
	void SuspendEpisode(const FBendsSectionId& Section, FName Beat);

	const UBendsEpisodeDefinition* GetDefinition() const { return Definition; }
	bool IsSubEpisode() const { return bSubEpisode; }
	bool IsPaused() const { return bPaused; }

	// セクション
	void SetSection(const FBendsSectionId& NewSection);
	bool AdvanceSection();
	void CompleteEpisode();

	const FBendsSectionId& GetCurrentSection() const { return CurrentSection; }
	const FGameplayTag& GetEpisodeId() const { return EpisodeId; }
	float GetTimeInSection() const { return TimeInSection; }
	bool IsRunning() const { return bRunning; }

	UBendsPhaseDriver* GetCurrentDriver() const { return CurrentDriver; }

	template <typename T>
	T* GetCurrentDriver() const { return Cast<T>(CurrentDriver); }

	// 再開するときの行
	FName GetResumeBeat() const { return ResumeBeat; }	// 覗くだけ（セクションに入るときに地点を決めるため）
	FName ConsumeResumeBeat(bool& bOutBeatEntered);		// ドライバーが最初の行を決めるときに 1 回だけ受け取る
	void SetNextEntryBeat(FName Beat); // 次のセクションを、指定した行から始める（ドライバーが別のセクションの行へ進むときに、Finish の前に呼ぶ）

	// アクターからの窓口。今のドライバーが対応していれば渡す
	bool NotifyObjective(const FGameplayTag& Objective);
	void ResolveHold(const FGameplayTag& EventTag);

	// 作戦の時計（CreateClock を呼んだルールだけが持つ）
	UBendsOperationClock* GetClock() const { return Clock; }

	// チェックポイント。Beat が None なら、今のセクションの最初から再開する
	void SaveCheckpoint(FName Beat = NAME_None, bool bBeatEntered = false);
	void RestartFromCheckpoint();
	virtual void OnPlayerDied(AController* Controller);

	// フラグ
	void AddFlag(const FGameplayTag& Flag, int32 Delta = 1);
	int32 GetFlag(const FGameplayTag& Flag) const;

	// イベント
	FBendsSectionChangedEvent& OnSectionChanged() { return SectionChangedEvent; }
	FBendsEpisodeEndedEvent& OnEpisodeEnded() { return EpisodeEndedEvent; }
	FBendsEpisodeSuspendedEvent& OnEpisodeSuspended() { return EpisodeSuspendedEvent; }

	// ドライバーから呼ぶ。NextSection が無効なら並び順の次へ
	void HandleDriverFinished(UBendsPhaseDriver* Driver, const FBendsSectionId& NextSection);
	void HandleDriverFailed(UBendsPhaseDriver* Driver);

	// UObject
	virtual UWorld* GetWorld() const override;

	// FTickableGameObject
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual bool IsTickable() const override { return bRunning && !bPaused; }
	virtual ETickableTickType GetTickableTickType() const override;
	virtual UWorld* GetTickableGameObjectWorld() const override { return GetWorld(); }

	void SendTrigger(const FGameplayTag& Trigger, const FBendsTriggerContext& Context);
	FBendsTriggerEvent& OnTriggerReceived() { return TriggerEvent; }

protected:
	// 派生クラスでセクションを登録する。Initialize の中で 1 回だけ呼ばれる
	virtual void BuildSections() {}

	// セクションを登録する。登録した順が基本の並び順になる
	template <typename T>
	T* AddSection(const FBendsSectionId& Section, bool bCheckpoint = false)
	{
		T* Driver = NewObject<T>(this);
		AddSectionDriver(Section, Driver, bCheckpoint);
		return Driver;
	}

	void AddSectionDriver(const FBendsSectionId& Section, UBendsPhaseDriver* Driver, bool bCheckpoint);

	UBendsOperationClock* CreateClock(const TArray<FBendsClockEvent>& Events, const TArray<FBendsClockSpeed>& Speeds);

	// フック
	virtual void OnEpisodeBegin() {}
	virtual void OnEpisodePaused() {}
	virtual void OnEpisodeResumed() {}
	virtual void OnSectionEntered(const FBendsSectionId& Section) {}
	virtual void OnSectionExited(const FBendsSectionId& Section) {}
	virtual void OnSectionTick(const FBendsSectionId& Section, float DeltaTime) {}
	virtual void OnSectionFailed(const FBendsSectionId& Section);
	virtual void OnEpisodeEnd(bool bCompleted) {}

	UBendsProgressSubsystem* GetProgress() const;

	// 定義から決まる。定義のないルールでは、派生クラスで設定する
	FGameplayTag EpisodeId;

	// OnSectionTick を呼ぶか（経過時間とドライバーの Tick は常に動く）
	bool bSectionTickEnabled = false;

	virtual void OnTrigger(const FGameplayTag& Trigger, const FBendsTriggerContext& Context) {}
	FBendsTriggerEvent TriggerEvent;

private:
	int32 FindSectionIndex(const FBendsSectionId& Section) const;
	void EndCurrentDriver();
	void StopRunning();

	UPROPERTY(Transient)
	TObjectPtr<const UBendsEpisodeDefinition> Definition = nullptr;

	UPROPERTY()
	TArray<FBendsSectionEntry> Sections;

	UPROPERTY(Transient)
	TObjectPtr<UBendsPhaseDriver> CurrentDriver = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UBendsOperationClock> Clock = nullptr;

	FBendsSectionChangedEvent SectionChangedEvent;
	FBendsEpisodeEndedEvent EpisodeEndedEvent;
	FBendsEpisodeSuspendedEvent EpisodeSuspendedEvent;

	FBendsSectionId CurrentSection;
	FBendsSectionId PendingSection;
	FName ResumeBeat;
	bool bResumeBeatEntered = false;
	float TimeInSection = 0.f;
	bool bRunning = false;
	bool bPaused = false;
	bool bClockWasPaused = false;
	bool bSubEpisode = false;
	bool bInTransition = false;
};

