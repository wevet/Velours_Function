// Copyright 2022 wevet works All Rights Reserved.

#include "Beat/BendsPhaseDriver_Beats.h"
#include "Beat/BendsBeatEpisodeRule.h"
#include "Beat/BendsBeatScript.h"
#include "Beat/BendsPresentationSubsystem.h"
#include "Episode/BendsEpisodeRule.h"
#include "Episode/BendsOperationClock.h"
#include "Progress/BendsProgressSubsystem.h"
#include "BendsCore.h"
#include "BendsCoreTags.h"
#include "Choice/BendsChoiceSubsystem.h"
#include "Line/BendsVoiceSubsystem.h"
#include "Beat/BendsBeatSubsystem.h"
#include "Episode/BendsEpisodeDefinition.h"
#include "World/BendsEnvironmentSubsystem.h"


#include UE_INLINE_GENERATED_CPP_BY_NAME(BendsPhaseDriver_Beats)

namespace BendsBeatDriver
{
	// 時間のかからない行がこれ以上続いたら、表の誤り（Branch の輪など）とみなす
	constexpr int32 MaxChain = 64;
}

UBendsPhaseDriver_Beats::UBendsPhaseDriver_Beats()
{
	bTickEnabled = true;
}


#pragma region Access
UBendsBeatEpisodeRule* UBendsPhaseDriver_Beats::GetBeatRule() const
{
	return Cast<UBendsBeatEpisodeRule>(GetRule());
}

const FBendsBeatScript* UBendsPhaseDriver_Beats::GetScript() const
{
	const UBendsBeatEpisodeRule* Rule = GetBeatRule();
	return Rule ? &Rule->GetScript() : nullptr;
}

const FBendsBeat* UBendsPhaseDriver_Beats::GetCurrentBeatData() const
{
	const FBendsBeatScript* Script = GetScript();
	return (Script && Script->GetBeats().IsValidIndex(CurrentIndex)) ? &Script->GetBeats()[CurrentIndex] : nullptr;
}

FName UBendsPhaseDriver_Beats::GetCurrentBeat() const
{
	const FBendsBeat* Beat = GetCurrentBeatData();
	return Beat ? Beat->Name : NAME_None;
}
#pragma endregion


#pragma region Lifecycle
void UBendsPhaseDriver_Beats::OnBegin()
{
	UBendsBeatEpisodeRule* Rule = GetBeatRule();
	const FBendsBeatScript* Script = GetScript();
	if (!Rule || !Script)
	{
		Finish();
		return;
	}

	const FBendsSectionId& Section = Rule->GetCurrentSection();

	// 再開する行、または前のセクションから渡された行
	bool bAlreadyEntered = false;
	const FName StartBeat = Rule->ConsumeResumeBeat(bAlreadyEntered);

	int32 Index = StartBeat.IsNone() ? INDEX_NONE : Script->FindIndex(StartBeat);
	if (Index != INDEX_NONE && !(Script->GetBeats()[Index].Section == Section))
	{
		UE_LOG(LogBends, Warning, TEXT("[Beats] %s is not in %s. Starting from the first beat."), *StartBeat.ToString(), *Section.ToString());
		Index = INDEX_NONE;
	}

	if (Index == INDEX_NONE)
	{
		bAlreadyEntered = false;
		if (const FBendsBeat* First = Script->FindFirstBeatInSection(Section))
		{
			Index = Script->FindIndex(First->Name);
		}
	}

	if (Index == INDEX_NONE)
	{
		UE_LOG(LogBends, Log, TEXT("[Beats] %s has no beats."), *Section.ToString());
		Finish();
		return;
	}

	TriggerHandle = Rule->OnTriggerReceived().AddUObject(this, &ThisClass::HandleTrigger);

	if (UBendsVoiceSubsystem* Voice = UBendsVoiceSubsystem::Get(this))
	{
		ConversationHandle = Voice->OnConversationFinished().AddUObject(this, &ThisClass::HandleConversationFinished);
	}

	if (UBendsBeatSubsystem* BeatSubsystem = UBendsBeatSubsystem::Get(this))
	{
		ActionFinishedHandle = BeatSubsystem->OnActionFinished().AddUObject(this, &ThisClass::HandleActionFinished);
	}

	ChainDepth = 0;
	EnterBeat(Index, bAlreadyEntered);
}

void UBendsPhaseDriver_Beats::OnEnd()
{
	CancelChoice();

	if (UBendsBeatEpisodeRule* Rule = GetBeatRule())
	{
		Rule->OnTriggerReceived().Remove(TriggerHandle);
	}
	TriggerHandle.Reset();

	if (UBendsVoiceSubsystem* Voice = UBendsVoiceSubsystem::Get(this))
	{
		Voice->OnConversationFinished().Remove(ConversationHandle);
	}
	ConversationHandle.Reset();

	if (UBendsBeatSubsystem* BeatSubsystem = UBendsBeatSubsystem::Get(this))
	{
		BeatSubsystem->OnActionFinished().Remove(ActionFinishedHandle);
	}
	ActionFinishedHandle.Reset();
	PendingActions.Reset();

	// 流れている台詞は止めない（次のセクションの最初の行にかかってもよい）
	ConversationId = INDEX_NONE;

	CurrentIndex = INDEX_NONE;
	TermCounts.Reset();
	bExternalDone = false;
	ExternalNext = NAME_None;
	bExiting = false;
	bHasPausedPresentation = false;
	bChoiceAfterLines = false;
	bReshowChoiceOnResume = false;
}

void UBendsPhaseDriver_Beats::OnTick(float DeltaTime)
{
	if (CurrentIndex == INDEX_NONE || bExiting)
	{
		return;
	}

	TimeInBeat += DeltaTime;
	ChainDepth = 0;
	TryAdvance();
}


void UBendsPhaseDriver_Beats::OnPause()
{
	// 演出は、サブが自分の行で上書きする。戻ったときにかけ直すために覚えておく
	if (const UBendsPresentationSubsystem* Presentation = UBendsPresentationSubsystem::Get(this))
	{
		PausedPresentation = Presentation->GetState();
		bHasPausedPresentation = true;
	}

	// 台詞は、今の台詞を言い終えてから止める
	if (ConversationId != INDEX_NONE)
	{
		if (UBendsVoiceSubsystem* Voice = UBendsVoiceSubsystem::Get(this))
		{
			Voice->PauseConversation(ConversationId);
		}
	}

	// 選択肢は閉じて、戻ったら出し直す
	if (ChoiceHandle != INDEX_NONE)
	{
		CancelChoice();
		bReshowChoiceOnResume = true;
	}
}

void UBendsPhaseDriver_Beats::OnResume()
{
	if (bHasPausedPresentation)
	{
		if (UBendsPresentationSubsystem* Presentation = UBendsPresentationSubsystem::Get(this))
		{
			Presentation->ApplyState(PausedPresentation);
		}
		bHasPausedPresentation = false;
	}

	if (ConversationId != INDEX_NONE)
	{
		if (UBendsVoiceSubsystem* Voice = UBendsVoiceSubsystem::Get(this))
		{
			Voice->ResumeConversation(ConversationId);
		}
	}

	if (bReshowChoiceOnResume)
	{
		bReshowChoiceOnResume = false;
		ShowBeatChoices();
	}

	// サブの間に条件が満たされたかもしれない（Done:SQ01 など）
	ChainDepth = 0;
	TryAdvance();
}
#pragma endregion


#pragma region Beat
void UBendsPhaseDriver_Beats::EnterBeat(int32 Index, bool bAlreadyEntered)
{
	UBendsBeatEpisodeRule* Rule = GetBeatRule();
	const FBendsBeatScript* Script = GetScript();
	if (!Rule || !Script || !Script->GetBeats().IsValidIndex(Index))
	{
		CurrentIndex = INDEX_NONE;
		Finish();
		return;
	}

	if (++ChainDepth > BendsBeatDriver::MaxChain)
	{
		UE_LOG(LogBends, Error, TEXT("[Beats] Too many beats in one frame at %s. Check Branch / Next for a loop."),
			*Script->GetBeats()[Index].Name.ToString());
		CurrentIndex = INDEX_NONE;
		return;
	}

	const FBendsBeat& Beat = Script->GetBeats()[Index];
	CurrentIndex = Index;
	TimeInBeat = 0.f;
	TermCounts.Init(0, Beat.Complete.Num());
	bExternalDone = false;
	ExternalNext = NAME_None;
	ConversationId = INDEX_NONE;   // 前の行の台詞は流れたままでよい（終わりの通知は受けない）
	bChoiceAfterLines = false;
	bReshowChoiceOnResume = false;
	PendingActions.Reset();

	UE_LOG(LogBends, Log, TEXT("[Beats] Enter %s%s"), *Beat.Name.ToString(), bAlreadyEntered ? TEXT(" (resumed)") : TEXT(""));

	if (!bAlreadyEntered)
	{
		// 1. チェックポイント（フラグは、この行に入る前の値で保存される）
		if (Beat.bCheckpoint)
		{
			Rule->SaveCheckpoint(Beat.Name);
		}

		// 2. 入ったときのフラグ
		FBendsBeatScript::ApplyFlags(Beat.FlagsEnter, UBendsProgressSubsystem::Get(this));
	}

	// 3〜5. 演出、時計、States（再開のときも、世界の状態をそろえるためにかけ直す）
	ApplyPresentation(Beat);
	ApplyClock(Beat);
	Rule->ApplyStates(Beat.States);

	// 6. 環境の表のこの行。本筋に戻ったとき・行に入ったあとの再開はとばす（保存した環境のまま）
	if (!bAlreadyEntered)
	{
		if (UBendsEnvironmentSubsystem* Environment = UBendsEnvironmentSubsystem::Get(this))
		{
			Environment->ApplyBeat(Rule->GetDefinition(), Beat.Name);
		}
	}

	// 7. アクション（パートを区切ったら、ここで終わる）
	if (!RunActions(Beat, bAlreadyEntered))
	{
		return;
	}

	// 8. Branch の行は時間をかけない
	if (Beat.Type == EBendsBeatType::Branch)
	{
		ExitBeat(NAME_None);
		return;
	}

	// 9. 台詞と選択肢
	const bool bLinesPlaying = StartBeatLines(Beat);
	if (Beat.Type == EBendsBeatType::Choice)
	{
		// 台詞があれば、言い終えてから選択肢を出す
		if (bLinesPlaying)
		{
			bChoiceAfterLines = true;
		}
		else
		{
			ShowBeatChoices();
		}
	}
	else if (Beat.Advance == EBendsBeatAdvance::DialogueEnd && !bLinesPlaying)
	{
		// 台詞がない → すぐ終わる
		bExternalDone = true;
	}
	else if (Beat.Advance == EBendsBeatAdvance::SequenceEnd && PendingActions.Num() == 0)
	{
		// 待つアクションがない（受け取るアクターがいない・すでに終わった）→ すぐ終わる
		bExternalDone = true;
	}

	// 10. すぐ条件を確かめる（Duration 0、満たされている Condition など）
	TryAdvance();
}

void UBendsPhaseDriver_Beats::ExitBeat(FName NextOverride)
{
	// 選択肢が開いたまま行を出るとき（トリガーで先に進んだなど）は閉じる
	CancelChoice();
	bChoiceAfterLines = false;

	const FBendsBeat* Beat = GetCurrentBeatData();
	const FBendsBeatScript* Script = GetScript();
	if (bExiting || !Beat || !Script)
	{
		return;
	}

	bExiting = true;
	UE_LOG(LogBends, Log, TEXT("[Beats] Exit %s"), *Beat->Name.ToString());

	// 出るときのフラグ（選択肢の Flags は、3-2 でこれより先に書く）
	UBendsProgressSubsystem* Progress = UBendsProgressSubsystem::Get(this);
	FBendsBeatScript::ApplyFlags(Beat->FlagsExit, Progress);

	// 次の行（Branch の条件には、出るときのフラグまで反映される）
	const FName Next = NextOverride.IsNone() ? Script->ResolveNext(*Beat, Progress) : NextOverride;

	bExiting = false;
	GoTo(Next);
}

void UBendsPhaseDriver_Beats::GoTo(FName Next)
{
	UBendsBeatEpisodeRule* Rule = GetBeatRule();
	const FBendsBeatScript* Script = GetScript();
	if (!Rule || !Script)
	{
		return;
	}

	// 表の終わり → ルールに任せる（残りのセクションに行がなければ、エピソードの完了）
	if (Next.IsNone())
	{
		CurrentIndex = INDEX_NONE;
		Finish();
		return;
	}

	const int32 Index = Script->FindIndex(Next);
	if (Index == INDEX_NONE)
	{
		UE_LOG(LogBends, Error, TEXT("[Beats] Next beat %s does not exist."), *Next.ToString());
		CurrentIndex = INDEX_NONE;
		Finish();
		return;
	}

	const FBendsBeat& NextBeat = Script->GetBeats()[Index];
	if (NextBeat.Section == Rule->GetCurrentSection())
	{
		EnterBeat(Index, false);
		return;
	}

	// 別のセクション → 次のドライバーがこの行から始める
	CurrentIndex = INDEX_NONE;
	Rule->SetNextEntryBeat(Next);
	Finish(NextBeat.Section);
}

void UBendsPhaseDriver_Beats::TryAdvance()
{
	if (bExiting || CurrentIndex == INDEX_NONE || IsPaused())
	{
		return;
	}

	if (IsAdvanceSatisfied())
	{
		ExitBeat(ExternalNext);
	}
}

bool UBendsPhaseDriver_Beats::IsAdvanceSatisfied() const
{
	const FBendsBeat* Beat = GetCurrentBeatData();
	if (!Beat)
	{
		return false;
	}

	// 外から終わらせた（台詞の終わり、選択、CompleteCurrentBeat、台詞のない DialogueEnd）
	if (bExternalDone)
	{
		return true;
	}

	// 選択肢の行は、選ぶか時間切れで終わる（HandleChoiceResult → CompleteCurrentBeat）
	// Duration は選択肢の制限時間として UBendsChoiceSubsystem に渡しているので、ここでは見ない
	if (Beat->Type == EBendsBeatType::Choice)
	{
		return false;
	}

	switch (Beat->Advance)
	{
	case EBendsBeatAdvance::Time:
		return TimeInBeat >= Beat->Duration;

	case EBendsBeatAdvance::DialogueEnd:
		// 台詞の終わりで HandleConversationFinished → CompleteCurrentBeat
		return false;

	case EBendsBeatAdvance::SequenceEnd:
		// 待つアクションが全部終わったら HandleActionFinished から終わる。Duration は上限（0 なら上限なし）
		return Beat->Duration > 0.f && TimeInBeat >= Beat->Duration;

	case EBendsBeatAdvance::Condition:
		return Beat->bHasWaitCondition
			&& FBendsBeatScript::EvaluateCondition(Beat->WaitCondition, UBendsProgressSubsystem::Get(this));

	case EBendsBeatAdvance::Objective:
	case EBendsBeatAdvance::Trigger:
		if (TermCounts.Num() == 0)
		{
			return false;
		}
		for (int32 Term = 0; Term < TermCounts.Num(); ++Term)
		{
			if (TermCounts[Term] < Beat->Complete[Term].Count)
			{
				return false;
			}
		}
		return true;

	default:
		return false;
	}
}


void UBendsPhaseDriver_Beats::CompleteCurrentBeat(FName NextOverride)
{
	if (CurrentIndex == INDEX_NONE)
	{
		return;
	}

	bExternalDone = true;
	ExternalNext = NextOverride;
	ChainDepth = 0;
	TryAdvance();
}

bool UBendsPhaseDriver_Beats::JumpTo(FName Beat)
{
	const FBendsBeatScript* Script = GetScript();
	if (!Script || bExiting || IsPaused())
	{
		return false;
	}

	if (Script->FindIndex(Beat) == INDEX_NONE)
	{
		UE_LOG(LogBends, Warning, TEXT("[Beats] Jump: %s does not exist."), *Beat.ToString());
		return false;
	}

	UE_LOG(LogBends, Warning, TEXT("[Beats] Jump %s -> %s"), *GetCurrentBeat().ToString(), *Beat.ToString());

	CancelChoice();
	bChoiceAfterLines = false;

	// 今の行の台詞を止める。先に ID を外し、止めたときの知らせで行が終わらないようにする
	if (ConversationId != INDEX_NONE)
	{
		const int32 Stopping = ConversationId;
		ConversationId = INDEX_NONE;
		if (UBendsVoiceSubsystem* Voice = UBendsVoiceSubsystem::Get(this))
		{
			Voice->StopConversation(Stopping);
		}
	}

	ChainDepth = 0;
	GoTo(Beat);
	return true;
}
#pragma endregion


#pragma region Apply
void UBendsPhaseDriver_Beats::ApplyPresentation(const FBendsBeat& Beat) const
{
	if (UBendsPresentationSubsystem* Presentation = UBendsPresentationSubsystem::Get(this))
	{
		Presentation->ApplyBeat(Beat.View, Beat.Input, Beat.UI);
	}
}

void UBendsPhaseDriver_Beats::ApplyClock(const FBendsBeat& Beat) const
{
	const UBendsBeatEpisodeRule* Rule = GetBeatRule();
	UBendsOperationClock* Clock = Rule ? Rule->GetClock() : nullptr;
	if (!Clock)
	{
		return;
	}

	// 時刻：まだ動いていなければ、ここから動かす
	if (Beat.bHasClockSet)
	{
		if (Clock->IsRunning())
		{
			Clock->JumpTo(Beat.ClockSet);
		}
		else
		{
			Clock->StartAt(Beat.ClockSet);
		}
	}

	// 速さ（0 なら前の行のまま）
	if (Beat.ClockScale > 0.f)
	{
		Clock->SetScaleOverride(Beat.ClockScale);
	}

	// 止まって待つ時刻（空なら前の行のまま）
	if (Beat.bHasClockHold)
	{
		Clock->SetSoftHold(Beat.ClockHold);
	}
}

bool UBendsPhaseDriver_Beats::RunActions(const FBendsBeat& Beat, bool bResumed)
{
	UBendsBeatSubsystem* BeatSubsystem = UBendsBeatSubsystem::Get(this);
	const UBendsBeatEpisodeRule* Rule = GetBeatRule();
	const UBendsEpisodeDefinition* Definition = Rule ? Rule->GetDefinition() : nullptr;

	bool bSuspend = false;
	bRunningActions = true;

	for (const FBendsBeatAction& Action : Beat.Actions)
	{
		if (Action.Tag == BendsCoreTags::TAG_Bends_Action_Episode_Suspend)
		{
			bSuspend = true;
			continue;
		}

		if (!BeatSubsystem)
		{
			continue;
		}

		FBendsBeatActionContext Context;
		Context.Tag = Action.Tag;
		Context.Param = Action.Param;
		Context.Beat = Beat.Name;
		Context.Episode = Definition ? Definition->BeatCode : NAME_None;
		Context.bResumed = bResumed;

		// 待つアクションは、届ける前に覚えておく（届けた中ですぐ終わることがある）
		const bool bWaitable = UBendsBeatSubsystem::IsWaitableAction(Action.Tag);
		if (bWaitable)
		{
			PendingActions.Add({ Action.Tag, Action.Param });
		}

		if (BeatSubsystem->DispatchAction(Context) == 0)
		{
			UE_LOG(LogBends, Warning, TEXT("[Beats] %s: no listener for %s=%s"), *Beat.Name.ToString(),
				*Action.Tag.ToString(), *Action.Param.ToString());

			// 受け取るアクターがいない → 待たない
			if (bWaitable)
			{
				RemovePendingAction(Action.Tag, Action.Param);
			}
		}
	}

	bRunningActions = false;

	// パートの区切りは、ほかのアクションを実行してから
	if (bSuspend)
	{
		return !SuspendHere(Beat);
	}
	return true;
}

bool UBendsPhaseDriver_Beats::SuspendHere(const FBendsBeat& Beat)
{
	UBendsBeatEpisodeRule* Rule = GetBeatRule();
	const FBendsBeatScript* Script = GetScript();
	if (!Rule || !Script)
	{
		return false;
	}

	if (!Rule->IsSubEpisode())
	{
		UE_LOG(LogBends, Warning, TEXT("[Beats] %s: Episode.Suspend is only for sub episodes. Ignored."), *Beat.Name.ToString());
		return false;
	}

	// この行を出たことにして、次の行を次のパートの始まりにする
	UBendsProgressSubsystem* Progress = UBendsProgressSubsystem::Get(this);
	FBendsBeatScript::ApplyFlags(Beat.FlagsExit, Progress);

	const FName Next = Script->ResolveNext(Beat, Progress);
	const FBendsBeat* NextBeat = Script->FindBeat(Next);
	CurrentIndex = INDEX_NONE;

	if (!NextBeat)
	{
		// 最後の行で区切った → 続きがないので、そのまま終わりへ進める
		UE_LOG(LogBends, Warning, TEXT("[Beats] %s: Episode.Suspend at the last beat. The episode continues to the end."), *Beat.Name.ToString());
		Finish();
		return true;
	}

	UE_LOG(LogBends, Log, TEXT("[Beats] Suspend at %s. Next part starts from %s"), *Beat.Name.ToString(), *Next.ToString());
	Rule->SuspendEpisode(NextBeat->Section, Next);
	return true;
}
#pragma endregion


#pragma region Complete
void UBendsPhaseDriver_Beats::HandleTrigger(const FGameplayTag& Trigger, const FBendsTriggerContext& Context)
{
	if (CountCompleteTerm(Trigger, Context.TargetName))
	{
		ChainDepth = 0;
		TryAdvance();
	}
}

bool UBendsPhaseDriver_Beats::NotifyObjective(const FGameplayTag& Objective)
{
	if (CountCompleteTerm(Objective, NAME_None))
	{
		ChainDepth = 0;
		TryAdvance();
		return true;
	}
	return false;
}

bool UBendsPhaseDriver_Beats::CountCompleteTerm(const FGameplayTag& Tag, FName Target)
{
	const FBendsBeat* Beat = GetCurrentBeatData();
	if (!Beat || IsPaused() || bExiting)
	{
		return false;
	}

	bool bCounted = false;
	for (int32 Term = 0; Term < Beat->Complete.Num(); ++Term)
	{
		const FBendsCompleteTerm& CompleteTerm = Beat->Complete[Term];
		if (CompleteTerm.Tag.MatchesTagExact(Tag) && (CompleteTerm.Target.IsNone() || CompleteTerm.Target == Target))
		{
			++TermCounts[Term];
			bCounted = true;
			UE_LOG(LogBends, Log, TEXT("[Beats] %s: %s%s%s %d/%d"), *Beat->Name.ToString(), *Tag.ToString(),
				Target.IsNone() ? TEXT("") : TEXT(":"), Target.IsNone() ? TEXT("") : *Target.ToString(),
				TermCounts[Term], CompleteTerm.Count);
		}
	}
	return bCounted;
}
#pragma endregion


#pragma region Lines
bool UBendsPhaseDriver_Beats::StartBeatLines(const FBendsBeat& Beat)
{
	UBendsVoiceSubsystem* Voice = UBendsVoiceSubsystem::Get(this);
	if (!Voice)
	{
		return false;
	}

	FBendsVoicePlayParams Params;
	Params.Layer = Beat.LineLayer;

	// 全部の台詞が見つからないと、PlayLines の中で会話が終わることがある。その通知を取りこぼさないように
	bStartingLines = true;
	bLinesEndedWhileStarting = false;

	int32 Id = INDEX_NONE;
	if (!Beat.Lines.TrimStartAndEnd().IsEmpty())
	{
		// Lines 列で明示（別のエピソードの台詞も書ける）
		TArray<FString> Parts;
		Beat.Lines.ParseIntoArray(Parts, TEXT("|"), true);

		TArray<FName> Ids;
		for (const FString& Part : Parts)
		{
			Ids.Add(FName(*Part.TrimStartAndEnd()));
		}
		Id = Voice->PlayLines(Ids, Params);
	}
	else
	{
		// 台詞のマスターの Beat 列から集める
		Id = Voice->PlayBeatLines(Beat.Name, Params);
	}

	bStartingLines = false;

	if (Id == INDEX_NONE || bLinesEndedWhileStarting)
	{
		ConversationId = INDEX_NONE;
		return false;
	}

	ConversationId = Id;
	return true;
}

void UBendsPhaseDriver_Beats::HandleConversationFinished(int32 InConversationId, bool bCompleted)
{
	if (bStartingLines)
	{
		bLinesEndedWhileStarting = true;
		return;
	}

	if (InConversationId != ConversationId || ConversationId == INDEX_NONE)
	{
		return; // 前の行の台詞など
	}
	ConversationId = INDEX_NONE;

	const FBendsBeat* Beat = GetCurrentBeatData();
	if (!Beat)
	{
		return;
	}

	if (bChoiceAfterLines)
	{
		bChoiceAfterLines = false;

		// 止まっている間なら、戻ったときに出す
		if (IsPaused())
		{
			bReshowChoiceOnResume = true;
		}
		else
		{
			ShowBeatChoices();
		}
		return;
	}

	// 別の会話に止められた（bCompleted が false）ときも、行は先へ進める
	if (Beat->Advance == EBendsBeatAdvance::DialogueEnd)
	{
		CompleteCurrentBeat();
	}
}
#pragma endregion


#pragma region Choice
void UBendsPhaseDriver_Beats::ShowBeatChoices()
{
	const FBendsBeat* Beat = GetCurrentBeatData();
	const FBendsBeatScript* Script = GetScript();
	UBendsChoiceSubsystem* ChoiceSubsystem = UBendsChoiceSubsystem::Get(this);
	if (!Beat || !Script || !ChoiceSubsystem)
	{
		return;
	}

	FBendsChoiceRequest Request;
	Request.TimeLimit = Beat->Duration;

	// 条件を満たす選択肢（Timeout は含まない）
	TArray<const FBendsChoice*> Choices;
	Script->GetChoices(Beat->Name, UBendsProgressSubsystem::Get(this), Choices);
	for (const FBendsChoice* Choice : Choices)
	{
		FBendsChoiceOption& Option = Request.Options.AddDefaulted_GetRef();
		Option.Id = Choice->Name;
		Option.Text = Choice->Text;
		Option.Slot = Choice->Slot;
	}

	// 時間切れの選択肢（画面には出ない）
	if (const FBendsChoice* Timeout = Script->FindTimeoutChoice(Beat->Name))
	{
		FBendsChoiceOption& Option = Request.Options.AddDefaulted_GetRef();
		Option.Id = Timeout->Name;
		Option.Slot = EBendsChoiceSlot::Timeout;
	}

	// 出せる選択肢がないときは、ShowChoices の中ですぐ時間切れとして結果が返る
	// （その結果で次の行に進み、そこでまた選択肢を出すことがある）
	ChoiceHandle = INDEX_NONE;
	bAwaitingChoice = true;
	const int32 Handle = ChoiceSubsystem->ShowChoices(Request, FBendsChoiceCallback::CreateUObject(this, &ThisClass::HandleChoiceResult));

	// 結果がまだ返っておらず、中で別の選択肢も出ていなければ、このハンドルを持つ
	if (bAwaitingChoice && ChoiceHandle == INDEX_NONE)
	{
		ChoiceHandle = Handle;
	}

}

void UBendsPhaseDriver_Beats::HandleChoiceResult(const FBendsChoiceResult& Result)
{
	bAwaitingChoice = false;
	ChoiceHandle = INDEX_NONE;

	if (Result.bCancelled)
	{
		return;
	}

	const FBendsBeatScript* Script = GetScript();
	const FBendsChoice* Choice = (Script && !Result.Id.IsNone()) ? Script->FindChoice(Result.Id) : nullptr;

	// 選択肢の Flags → （ExitBeat の中で）行の FlagsExit → 次の行
	if (Choice)
	{
		UE_LOG(LogBends, Log, TEXT("[Beats] Choice %s%s"), *Choice->Name.ToString(), Result.bTimeout ? TEXT(" (timeout)") : TEXT(""));
		FBendsBeatScript::ApplyFlags(Choice->Flags, UBendsProgressSubsystem::Get(this));
	}
	else if (Result.bTimeout)
	{
		UE_LOG(LogBends, Log, TEXT("[Beats] Choice timeout (no Timeout choice)"));
	}

	CompleteCurrentBeat(Choice ? Choice->Next : NAME_None);
}

void UBendsPhaseDriver_Beats::CancelChoice()
{
	if (ChoiceHandle == INDEX_NONE)
	{
		return;
	}

	const int32 Handle = ChoiceHandle;
	ChoiceHandle = INDEX_NONE;
	if (UBendsChoiceSubsystem* ChoiceSubsystem = UBendsChoiceSubsystem::Get(this))
	{
		ChoiceSubsystem->CancelChoices(Handle);
	}
}
#pragma endregion


#pragma region Waitable Actions
void UBendsPhaseDriver_Beats::HandleActionFinished(const FGameplayTag& Tag, FName Param)
{
	if (!RemovePendingAction(Tag, Param))
	{
		return; // この行が待っているアクションではない
	}

	// アクションを出している最中なら、EnterBeat の 8 で確かめる
	if (bRunningActions || PendingActions.Num() > 0)
	{
		return;
	}

	const FBendsBeat* Beat = GetCurrentBeatData();
	if (Beat && Beat->Type != EBendsBeatType::Choice && Beat->Advance == EBendsBeatAdvance::SequenceEnd)
	{
		CompleteCurrentBeat();
	}
}

bool UBendsPhaseDriver_Beats::RemovePendingAction(const FGameplayTag& Tag, FName Param)
{
	const int32 Index = PendingActions.IndexOfByPredicate([&](const FPendingAction& Pending)
		{
			return Pending.Tag == Tag && Pending.Param == Param;
		});

	if (Index == INDEX_NONE)
	{
		return false;
	}
	PendingActions.RemoveAt(Index);
	return true;
}
#pragma endregion


