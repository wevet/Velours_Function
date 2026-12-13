// Copyright 2022 wevet works All Rights Reserved.

#include "Beat/BendsSequenceListenerComponent.h"
#include "BendsCore.h"
#include "BendsCoreTags.h"
#include "LevelSequenceActor.h"
#include "LevelSequencePlayer.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(BendsSequenceListenerComponent)

UBendsSequenceListenerComponent::UBendsSequenceListenerComponent()
{
	bReceiveReplay = false;
}

bool UBendsSequenceListenerComponent::Accepts(const FBendsBeatActionContext& Context) const
{
	// Actions の設定は見ない。Sequence.Play で、ListenerId が同じものだけ
	return !ListenerId.IsNone()
		&& Context.Tag.MatchesTagExact(BendsCoreTags::TAG_Bends_Action_Sequence_Play)
		&& Context.Param == ListenerId;
}

void UBendsSequenceListenerComponent::BeginPlay()
{
	if (ListenerId.IsNone())
	{
		UE_LOG(LogBends, Warning, TEXT("[Sequence] %s has no ListenerId."), *GetNameSafe(GetOwner()));
	}

	if (ULevelSequencePlayer* Player = GetPlayer())
	{
		Player->OnFinished.AddUniqueDynamic(this, &ThisClass::HandleSequenceFinished);
		bBound = true;
	}
	else
	{
		UE_LOG(LogBends, Warning, TEXT("[Sequence] %s is not a Level Sequence Actor."), *GetNameSafe(GetOwner()));
	}

	// 終わりの通知を受けられるようにしてから登録する
	Super::BeginPlay();
}

void UBendsSequenceListenerComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (bBound)
	{
		if (ULevelSequencePlayer* Player = GetPlayer())
		{
			Player->OnFinished.RemoveDynamic(this, &ThisClass::HandleSequenceFinished);
		}
		bBound = false;
	}

	// 再生の途中でアクターが外れた → 行が止まらないように、終わったことにする
	FinishPlaying();

	Super::EndPlay(EndPlayReason);
}

void UBendsSequenceListenerComponent::HandleAction(const FBendsBeatActionContext& Context)
{
	if (Context.bReplay)
	{
		return;
	}

	ULevelSequencePlayer* Player = GetPlayer();
	if (!Player)
	{
		// 再生できない → すぐ終わったことにする
		FinishAction(Context.Tag, Context.Param);
		return;
	}

	PlayingTag = Context.Tag;
	PlayingParam = Context.Param;
	bPlaying = true;

	UE_LOG(LogBends, Log, TEXT("[Sequence] Play %s"), *ListenerId.ToString());

	// 最初から再生する（本筋に戻ったときにもう一度届いたときも）
	Player->SetPlaybackPosition(FMovieSceneSequencePlaybackParams(Player->GetStartTime().Time, EUpdatePositionMethod::Jump));
	Player->Play();
}

void UBendsSequenceListenerComponent::HandleSequenceFinished()
{
	FinishPlaying();
}

void UBendsSequenceListenerComponent::FinishPlaying()
{
	if (!bPlaying)
	{
		return;
	}
	bPlaying = false;
	FinishAction(PlayingTag, PlayingParam);
}

ULevelSequencePlayer* UBendsSequenceListenerComponent::GetPlayer() const
{
	const ALevelSequenceActor* SequenceActor = Cast<ALevelSequenceActor>(GetOwner());
	return SequenceActor ? SequenceActor->GetSequencePlayer() : nullptr;
}

