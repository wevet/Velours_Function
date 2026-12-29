// Copyright 2022 wevet works All Rights Reserved.

#include "Episode/BendsEpisodeSubsystem.h"
#include "Episode/BendsEpisodeRule.h"
#include "Episode/BendsEpisodeDefinition.h"
#include "Beat/BendsBeatScript.h"
#include "Progress/BendsProgressSubsystem.h"
#include "BendsCore.h"
#include "BendsCoreSettings.h"
#include "World/BendsWorldTimeSubsystem.h"
#include "BendsDevSettings.h"
#include "World/BendsPoint.h"

#include "EngineUtils.h"
#include "Engine/World.h"
#include "TimerManager.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(BendsEpisodeSubsystem)

UBendsEpisodeSubsystem* UBendsEpisodeSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	return World ? World->GetSubsystem<UBendsEpisodeSubsystem>() : nullptr;
}

bool UBendsEpisodeSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UBendsEpisodeSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	// アクターの BeginPlay（地点の登録など）が済んでから始める
	InWorld.GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateUObject(this, &ThisClass::AutoStart));
}

void UBendsEpisodeSubsystem::Deinitialize()
{
	ShutdownAll();
	Super::Deinitialize();
}

#pragma region Start
void UBendsEpisodeSubsystem::AutoStart()
{
	if (MainRule)
	{
		return; // すでにだれかが始めた
	}

	UBendsProgressSubsystem* Progress = UBendsProgressSubsystem::Get(this);

	// 続きからのとき、保存したときに遊んでいたサブ（本筋の再開で ConsumeResume される前に覚えておく）
	const bool bResume = Progress && Progress->IsResumePending();
	const FGameplayTag PlayingSub = bResume ? Progress->GetPlayingSubEpisode() : FGameplayTag();

	const UBendsEpisodeDefinition* Main = ResolveStartEpisode(true);
	if (!Main || !StartEpisode(Main))
	{
		return;
	}

	if (const UBendsEpisodeDefinition* Sub = UBendsCoreSettings::FindEpisode(PlayingSub))
	{
		StartSubInternal(Sub, false);
	}
}

const UBendsEpisodeDefinition* UBendsEpisodeSubsystem::ResolveStartEpisode(bool bConsume) const
{
	const UWorld* World = GetWorld();
	UBendsProgressSubsystem* Progress = UBendsProgressSubsystem::Get(this);

	// 1. URL の ?Episode=PR（開発用。BeatCode で指定する）
	if (World)
	{
		if (const TCHAR* Code = World->URL.GetOption(TEXT("Episode="), nullptr))
		{
			const UBendsEpisodeDefinition* Definition = UBendsCoreSettings::FindEpisodeByCode(FName(Code));
			if (Definition && Definition->Kind == EBendsEpisodeKind::Main)
			{
				return Definition;
			}

			UE_LOG(LogBends, Warning, TEXT("[Episode] ?Episode=%s is not a main episode in the settings."), Code);
		}
	}

#if WITH_EDITOR
	// 2. エディタで遊ぶとき（PIE）、ツールバーで選んだエピソード（開発用。自分だけの設定）
	if (World && World->IsPlayInEditor())
	{
		const FName Code = GetDefault<UBendsDevSettings>()->PlayEpisode;
		if (!Code.IsNone())
		{
			const UBendsEpisodeDefinition* Definition = UBendsCoreSettings::FindEpisodeByCode(Code);
			if (Definition && Definition->Kind == EBendsEpisodeKind::Main)
			{
				if (bConsume)
				{
					UE_LOG(LogBends, Log, TEXT("[Episode] Play episode %s (editor setting)"), *Code.ToString());
				}
				return Definition;
			}

			UE_LOG(LogBends, Warning, TEXT("[Episode] Play episode %s is not a main episode in the settings."), *Code.ToString());
		}
	}
#endif

	// 3. 本筋の予約
	if (Progress)
	{
		const FGameplayTag Next = bConsume ? Progress->ConsumeNextEpisode() : Progress->GetNextEpisode();
		if (const UBendsEpisodeDefinition* Definition = UBendsCoreSettings::FindEpisode(Next))
		{
			return Definition;
		}
	}

	// 4. 続きから
	if (Progress && Progress->IsResumePending())
	{
		if (const UBendsEpisodeDefinition* Definition = UBendsCoreSettings::FindEpisode(Progress->GetCheckpointEpisode()))
		{
			return Definition;
		}
	}

	// 5. 設定の既定（空なら自動では始めない）
	return UBendsCoreSettings::FindEpisode(GetDefault<UBendsCoreSettings>()->DefaultEpisode);
}

UBendsEpisodeRule* UBendsEpisodeSubsystem::StartEpisode(const UBendsEpisodeDefinition* Definition)
{
	if (Definition && Definition->Kind != EBendsEpisodeKind::Main)
	{
		UE_LOG(LogBends, Warning, TEXT("[Episode] StartEpisode: %s is not a main episode."), *GetNameSafe(Definition));
		return nullptr;
	}

	// 保存からの再開なら、保存した時刻のまま始める
	const UBendsProgressSubsystem* ResumeProgress = UBendsProgressSubsystem::Get(this);
	const bool bResuming = Definition && ResumeProgress && ResumeProgress->IsResumePending()
		&& ResumeProgress->GetCheckpointEpisode() == Definition->Episode;

	UBendsEpisodeRule* Rule = CreateRule(Definition, false);
	if (!Rule)
	{
		return nullptr;
	}

	// 今の本筋（と遊んでいるサブ）を置き換える。途中のサブの記録はそのまま残る
	if (PlayingSubRule)
	{
		UBendsEpisodeRule* Sub = PlayingSubRule;
		if (UBendsProgressSubsystem* Progress = UBendsProgressSubsystem::Get(this))
		{
			Progress->AbortSubEpisode(Sub->GetEpisodeId());
		}
		FinishRule(Sub, EBendsEpisodeResult::Aborted);
	}
	if (MainRule)
	{
		FinishRule(MainRule, EBendsEpisodeResult::Replaced);
	}

	MainRule = Rule;
	UE_LOG(LogBends, Log, TEXT("[Episode] Start main %s"), *Rule->GetEpisodeId().ToString());

	// 先に知らせる（受け手がルールのイベントに登録してから始まるように）
	EpisodeStarted.Broadcast(Rule);
	BeginRule(Rule, !bResuming);
	return Rule;
}

UBendsEpisodeRule* UBendsEpisodeSubsystem::StartSubEpisode(const UBendsEpisodeDefinition* Definition)
{
	if (!CanStartSubEpisode(Definition))
	{
		UE_LOG(LogBends, Warning, TEXT("[Episode] Cannot start sub %s (state %d)."), *GetNameSafe(Definition),
			static_cast<int32>(GetEpisodeState(Definition)));
		return nullptr;
	}

	StartSubInternal(Definition, true);
	return PlayingSubRule;
}

void UBendsEpisodeSubsystem::StartSubInternal(const UBendsEpisodeDefinition* Definition, bool bApplyStartWindow)
{
	if (!MainRule || PlayingSubRule)
	{
		return;
	}

	UBendsEpisodeRule* Rule = CreateRule(Definition, true);
	if (!Rule)
	{
		return;
	}

	// 先にサブの記録を作る（本筋を止めるときの保存に、遊んでいるサブとして入るように）
	if (UBendsProgressSubsystem* Progress = UBendsProgressSubsystem::Get(this))
	{
		Progress->BeginSubEpisode(Rule->GetEpisodeId());
	}

	// 本筋は今の行をチェックポイントにして止まる
	MainRule->PauseEpisode();

	PlayingSubRule = Rule;
	UE_LOG(LogBends, Log, TEXT("[Episode] Start sub %s"), *Rule->GetEpisodeId().ToString());

	EpisodeStarted.Broadcast(Rule);
	BeginRule(Rule, bApplyStartWindow);
}

void UBendsEpisodeSubsystem::AbortSubEpisode()
{
	if (UBendsEpisodeRule* Sub = PlayingSubRule)
	{
		if (UBendsProgressSubsystem* Progress = UBendsProgressSubsystem::Get(this))
		{
			Progress->AbortSubEpisode(Sub->GetEpisodeId());
		}
		FinishRule(Sub, EBendsEpisodeResult::Aborted);
	}
}

UBendsEpisodeRule* UBendsEpisodeSubsystem::CreateRule(const UBendsEpisodeDefinition* Definition, bool bSubEpisode)
{
	if (!Definition || !Definition->RuleClass || Definition->RuleClass->HasAnyClassFlags(CLASS_Abstract))
	{
		UE_LOG(LogBends, Error, TEXT("[Episode] %s has no valid RuleClass."), *GetNameSafe(Definition));
		return nullptr;
	}

	UBendsEpisodeRule* Rule = NewObject<UBendsEpisodeRule>(this, Definition->RuleClass);
	Rule->SetDefinition(Definition);
	Rule->SetSubEpisode(bSubEpisode);
	Rule->Initialize();
	Rule->OnEpisodeEnded().AddUObject(this, &ThisClass::HandleRuleEnded, Rule);
	Rule->OnEpisodeSuspended().AddUObject(this, &ThisClass::HandleRuleSuspended, Rule);
	return Rule;
}

void UBendsEpisodeSubsystem::BeginRule(UBendsEpisodeRule* Rule, bool bApplyStartWindow)
{
	if (!Rule)
	{
		return;
	}

	const UBendsEpisodeDefinition* Definition = Rule->GetDefinition();
	UBendsWorldTimeSubsystem* WorldTime = UBendsWorldTimeSubsystem::Get(this);

	const bool bNeedSkip = bApplyStartWindow && Definition && WorldTime
		&& Definition->Environment.bUseStartWindow
		&& !WorldTime->IsInWindow(Definition->Environment.StartFrom, Definition->Environment.StartTo);

	if (!bNeedSkip)
	{
		Rule->BeginEpisode();
		return;
	}

	UE_LOG(LogBends, Log, TEXT("[Episode] %s waits for %.2f-%.2f."), *Rule->GetEpisodeId().ToString(),
		Definition->Environment.StartFrom, Definition->Environment.StartTo);

	// 時刻を進めている間は操作を止める（暗転はしない。空が流れるのを見せる）
	if (UBendsPresentationSubsystem* Presentation = UBendsPresentationSubsystem::Get(this))
	{
		if (!bSkipInputLocked)
		{
			SkipPresentation = Presentation->GetState();
			bSkipInputLocked = true;
		}
		FBendsPresentationState Locked = SkipPresentation;
		Locked.Input = EBendsBeatInput::None;
		Presentation->ApplyState(Locked, 0.f);
	}

	PendingBeginRule = Rule;
	WorldTime->SkipTo(Definition->Environment.StartFrom, GetDefault<UBendsCoreSettings>()->TimeSkipDuration,
		FSimpleDelegate::CreateUObject(this, &ThisClass::HandleTimeSkipFinished));
}

void UBendsEpisodeSubsystem::HandleTimeSkipFinished()
{
	// 操作を戻す（このあと、最初の行が自分の演出をかける）
	if (bSkipInputLocked)
	{
		bSkipInputLocked = false;
		if (UBendsPresentationSubsystem* Presentation = UBendsPresentationSubsystem::Get(this))
		{
			Presentation->ApplyState(SkipPresentation, 0.f);
		}
	}

	UBendsEpisodeRule* Rule = PendingBeginRule;
	PendingBeginRule = nullptr;

	// 進めている間に置き換えられていたら、始めない
	if (Rule && (Rule == MainRule || Rule == PlayingSubRule))
	{
		Rule->BeginEpisode();
	}
}
#pragma endregion


#pragma region State
EBendsEpisodeState UBendsEpisodeSubsystem::GetEpisodeState(const UBendsEpisodeDefinition* Definition) const
{
	const UBendsProgressSubsystem* Progress = UBendsProgressSubsystem::Get(this);
	if (!Definition || !Progress)
	{
		return EBendsEpisodeState::Locked;
	}

	if (Progress->IsEpisodeCompleted(Definition->Episode))
	{
		return EBendsEpisodeState::Completed;
	}
	if (PlayingSubRule && PlayingSubRule->GetDefinition() == Definition)
	{
		return EBendsEpisodeState::Playing;
	}
	if (Progress->FindSubRecord(Definition->Episode))
	{
		// 記録があって遊んでいなければ、途中（ロード直後の Playing も同じ）
		return EBendsEpisodeState::Held;
	}
	if (!AreRequirementsMet(Definition) || IsOriginBusy(Definition))
	{
		return EBendsEpisodeState::Locked;
	}
	return EBendsEpisodeState::Available;
}

bool UBendsEpisodeSubsystem::CanStartSubEpisode(const UBendsEpisodeDefinition* Definition) const
{
	if (!Definition || Definition->Kind != EBendsEpisodeKind::Sub || !MainRule || PlayingSubRule)
	{
		return false;
	}

	const EBendsEpisodeState State = GetEpisodeState(Definition);
	return State == EBendsEpisodeState::Available || State == EBendsEpisodeState::Held;
}

bool UBendsEpisodeSubsystem::AreRequirementsMet(const UBendsEpisodeDefinition* Definition) const
{
	const UBendsProgressSubsystem* Progress = UBendsProgressSubsystem::Get(this);
	if (!Progress)
	{
		return false;
	}

	for (const FGameplayTag& Required : Definition->RequiredEpisodes)
	{
		if (!Progress->IsEpisodeCompleted(Required))
		{
			return false;
		}
	}

	if (!Definition->RequiredCondition.TrimStartAndEnd().IsEmpty())
	{
		FBendsFlagCondition Condition;
		const FString& FlagPrefix = GetDefault<UBendsCoreSettings>()->FlagTagPrefix;
		if (!FBendsBeatScript::ParseCondition(FlagPrefix, Definition->RequiredCondition, Condition)
			|| !FBendsBeatScript::EvaluateCondition(Condition, Progress))
		{
			return false;
		}
	}
	return true;
}

bool UBendsEpisodeSubsystem::IsOriginBusy(const UBendsEpisodeDefinition* Definition) const
{
	if (!Definition->Origin.IsValid())
	{
		return false;
	}

	// 同じ発生元の、途中（Playing か Held）のサブがあるか
	if (const UBendsProgressSubsystem* Progress = UBendsProgressSubsystem::Get(this))
	{
		for (const TPair<FGameplayTag, FBendsEpisodeRecord>& Pair : Progress->GetSubRecords())
		{
			if (Pair.Key == Definition->Episode)
			{
				continue;
			}

			const UBendsEpisodeDefinition* Other = UBendsCoreSettings::FindEpisode(Pair.Key);
			if (Other && Other->Origin == Definition->Origin)
			{
				return true;
			}
		}
	}
	return false;
}

AActor* UBendsEpisodeSubsystem::FindStartSpot(UWorld* World)
{
	const UBendsEpisodeSubsystem* Episodes = World ? Get(World) : nullptr;
	const UBendsEpisodeDefinition* Definition = Episodes ? Episodes->ResolveStartEpisode(false) : nullptr;
	if (!Definition)
	{
		return nullptr;
	}

	// プレイヤーが入るときは、地点の BeginPlay（登録）がまだなので、アクターを直接探す
	const FBendsSectionId Start = FBendsSectionId::MakeStart();
	for (TActorIterator<ABendsPoint> It(World); It; ++It)
	{
		if (It->GetEpisodeTag() == Definition->Episode && It->GetSection() == Start && It->GetPointIndex() == 0)
		{
			return *It;
		}
	}

	UE_LOG(LogBends, Warning, TEXT("[Episode] No start point (Start, 0) for %s. Using a PlayerStart."), *Definition->Episode.ToString());
	return nullptr;
}
#pragma endregion


#pragma region Finish
void UBendsEpisodeSubsystem::HandleRuleEnded(bool bCompleted, UBendsEpisodeRule* Rule)
{
	FinishRuleNextTick(Rule, bCompleted ? EBendsEpisodeResult::Completed : EBendsEpisodeResult::Aborted);
}

void UBendsEpisodeSubsystem::HandleRuleSuspended(UBendsEpisodeRule* Rule)
{
	FinishRuleNextTick(Rule, EBendsEpisodeResult::Suspended);
}

void UBendsEpisodeSubsystem::FinishRuleNextTick(UBendsEpisodeRule* Rule, EBendsEpisodeResult Result)
{
	// ルールのドライバーの中から呼ばれるので、次のフレームで片付ける
	TWeakObjectPtr<UBendsEpisodeRule> WeakRule(Rule);
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this, [this, WeakRule, Result]()
			{
				FinishRule(WeakRule.Get(), Result);
			}));
	}
}

void UBendsEpisodeSubsystem::FinishRule(UBendsEpisodeRule* Rule, EBendsEpisodeResult Result)
{
	if (!Rule)
	{
		return;
	}

	if (Rule == PlayingSubRule)
	{
		UE_LOG(LogBends, Log, TEXT("[Episode] Sub %s finished (%d)"), *Rule->GetEpisodeId().ToString(), static_cast<int32>(Result));

		PlayingSubRule = nullptr;
		EpisodeFinished.Broadcast(Rule, Result);
		Rule->Shutdown();

		// 本筋を再開する
		if (MainRule)
		{
			MainRule->ResumeEpisode();
		}
		return;
	}

	if (Rule == MainRule)
	{
		UE_LOG(LogBends, Log, TEXT("[Episode] Main %s finished (%d)"), *Rule->GetEpisodeId().ToString(), static_cast<int32>(Result));

		const FGameplayTag EpisodeId = Rule->GetEpisodeId();
		MainRule = nullptr;
		EpisodeFinished.Broadcast(Rule, Result);
		Rule->Shutdown();

		// 本筋が完了した → 次のエピソード（同じワールドのまま）
		if (Result == EBendsEpisodeResult::Completed && GetDefault<UBendsCoreSettings>()->bAutoStartNextEpisode)
		{
			if (const UBendsEpisodeDefinition* Next = UBendsCoreSettings::FindNextEpisode(EpisodeId))
			{
				StartEpisode(Next);
			}
		}
	}
}

void UBendsEpisodeSubsystem::ShutdownAll()
{
	PendingBeginRule = nullptr;
	bSkipInputLocked = false;

	if (UBendsEpisodeRule* Sub = PlayingSubRule)
	{
		PlayingSubRule = nullptr;
		Sub->Shutdown();
	}

	if (UBendsEpisodeRule* Main = MainRule)
	{
		MainRule = nullptr;
		Main->Shutdown();
	}
}
#pragma endregion

