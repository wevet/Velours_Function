// Copyright 2022 wevet works All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Tickable.h"
#include "GameplayTagContainer.h"
#include "Game/BendsViewMode.h"
#include "Episode/BendsSectionId.h"
#include "BendsEpisodeRule.generated.h"

class ABendsGameModeBase;
class UBendsProgressSubsystem;
class UBendsPhaseDriver;
class UBendsOperationClock;
class AController;
struct FBendsClockEvent;
struct FBendsClockSpeed;

DECLARE_MULTICAST_DELEGATE_TwoParams(FBendsSectionChangedEvent, const FBendsSectionId& /*OldSection*/, const FBendsSectionId& /*NewSection*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FBendsEpisodeEndedEvent, bool /*bCompleted*/);

/** 
* Section registration details. UPROPERTY is used to ensure the GC preserves the driver. 
*/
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
	AActor* Instigator = nullptr;   // 操作したポーンなど
	AActor* Target = nullptr;       // インタラクト対象など
	EBendsViewMode ViewMode = EBendsViewMode::FirstPerson;
};

DECLARE_MULTICAST_DELEGATE_TwoParams(FBendsTriggerEvent, const FGameplayTag& /*Trigger*/, const FBendsTriggerContext& /*Context*/);

/**
 * The foundation for the rules that govern the progression of a single episode.
 * It manages the sequence of sections (Start, Phase 1–N, End), transitions, checkpoints, and flags.
 * The manner in which each section ends is left to the driver (UBendsPhaseDriver),
 * and derived classes register sections and drivers using `BuildSections`.
 */
UCLASS(Abstract)
class BENDSCORE_API UBendsEpisodeRule : public UObject, public FTickableGameObject
{
	GENERATED_BODY()

public:
	// GameMode から呼ぶ。Initialize はアクターの BeginPlay より前、BeginEpisode は後
	virtual void Initialize(ABendsGameModeBase* InGameMode);
	virtual void BeginEpisode();
	virtual void Shutdown();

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

	// チェックポイントから再開するときの行。ドライバーが最初の行を決めるときに 1 回だけ受け取る
	FName ConsumeResumeBeat();

	// アクターからの窓口。今のドライバーが対応していれば渡す
	bool NotifyObjective(const FGameplayTag& Objective);
	void ResolveHold(const FGameplayTag& EventTag);

	// 作戦の時計（CreateClock を呼んだルールだけが持つ）
	UBendsOperationClock* GetClock() const { return Clock; }

	// チェックポイント。Beat が None なら、今のセクションの最初から再開する
	void SaveCheckpoint(FName Beat = NAME_None);
	void RestartFromCheckpoint();
	virtual void OnPlayerDied(AController* Controller);

	// フラグ
	void AddFlag(const FGameplayTag& Flag, int32 Delta = 1);
	int32 GetFlag(const FGameplayTag& Flag) const;

	// イベント
	FBendsSectionChangedEvent& OnSectionChanged() { return SectionChangedEvent; }
	FBendsEpisodeEndedEvent& OnEpisodeEnded() { return EpisodeEndedEvent; }

	// ドライバーから呼ぶ。NextSection が無効なら並び順の次へ
	void HandleDriverFinished(UBendsPhaseDriver* Driver, const FBendsSectionId& NextSection);
	void HandleDriverFailed(UBendsPhaseDriver* Driver);

	// UObject
	virtual UWorld* GetWorld() const override;

	// FTickableGameObject
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual bool IsTickable() const override { return bRunning; }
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
	virtual void OnSectionEntered(const FBendsSectionId& Section) {}
	virtual void OnSectionExited(const FBendsSectionId& Section) {}
	virtual void OnSectionTick(const FBendsSectionId& Section, float DeltaTime) {}
	virtual void OnSectionFailed(const FBendsSectionId& Section);
	virtual void OnEpisodeEnd(bool bCompleted) {}

	ABendsGameModeBase* GetBendsGameMode() const { return GameMode.Get(); }
	UBendsProgressSubsystem* GetProgress() const;

	// 派生クラスのコンストラクタ（または Initialize）で設定する
	FGameplayTag EpisodeId;

	// OnSectionTick を呼ぶか（経過時間とドライバーの Tick は常に動く）
	bool bSectionTickEnabled = false;

	virtual void OnTrigger(const FGameplayTag& Trigger, const FBendsTriggerContext& Context) {}
	FBendsTriggerEvent TriggerEvent;

private:
	int32 FindSectionIndex(const FBendsSectionId& Section) const;
	void EndCurrentDriver();

	UPROPERTY()
	TArray<FBendsSectionEntry> Sections;

	UPROPERTY(Transient)
	TObjectPtr<UBendsPhaseDriver> CurrentDriver = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UBendsOperationClock> Clock = nullptr;

	FBendsSectionChangedEvent SectionChangedEvent;
	FBendsEpisodeEndedEvent EpisodeEndedEvent;

	TWeakObjectPtr<ABendsGameModeBase> GameMode;
	FBendsSectionId CurrentSection;
	FBendsSectionId PendingSection;
	FName ResumeBeat;
	float TimeInSection = 0.f;
	bool bRunning = false;
	bool bInTransition = false;
};

