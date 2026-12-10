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

	ChainDepth = 0;
	EnterBeat(Index, bAlreadyEntered);
}

void UBendsPhaseDriver_Beats::OnEnd()
{
	if (UBendsBeatEpisodeRule* Rule = GetBeatRule())
	{
		Rule->OnTriggerReceived().Remove(TriggerHandle);
	}
	TriggerHandle.Reset();

	CurrentIndex = INDEX_NONE;
	TermCounts.Reset();
	bExternalDone = false;
	ExternalNext = NAME_None;
	bExiting = false;
	bHasPausedPresentation = false;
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

	// 6. アクション（パートを区切ったら、ここで終わる）
	if (!RunActions(Beat))
	{
		return;
	}

	// 7. Branch の行は時間をかけない。ほかは、すぐ条件を確かめる（Duration 0、満たされている Condition など）
	if (Beat.Type == EBendsBeatType::Branch)
	{
		ExitBeat(NAME_None);
		return;
	}
	TryAdvance();
}

void UBendsPhaseDriver_Beats::ExitBeat(FName NextOverride)
{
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

	if (bExternalDone)
	{
		return true;
	}

	// 選択肢、台詞、カットシーンは外から終わらせる（3-2、3-3）。それまでは Duration を仮の上限にする
	if (Beat->Type == EBendsBeatType::Choice
		|| Beat->Advance == EBendsBeatAdvance::DialogueEnd
		|| Beat->Advance == EBendsBeatAdvance::SequenceEnd)
	{
		return Beat->Duration > 0.f && TimeInBeat >= Beat->Duration;
	}

	switch (Beat->Advance)
	{
	case EBendsBeatAdvance::Time:
		return TimeInBeat >= Beat->Duration;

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

bool UBendsPhaseDriver_Beats::RunActions(const FBendsBeat& Beat)
{
	bool bSuspend = false;

	for (const FBendsBeatAction& Action : Beat.Actions)
	{
		if (Action.Tag == BendsCoreTags::TAG_Bends_Action_Episode_Suspend)
		{
			bSuspend = true;
			continue;
		}

		// ほかのアクションは、3-3（UBendsBeatSubsystem）で世界のアクターに知らせる
		UE_LOG(LogBends, Log, TEXT("[Beats] Action %s %s"), *Action.Tag.ToString(), *Action.Param.ToString());
	}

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

