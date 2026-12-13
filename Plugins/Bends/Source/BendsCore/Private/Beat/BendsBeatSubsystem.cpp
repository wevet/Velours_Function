// Copyright 2022 wevet works All Rights Reserved.

#include "Beat/BendsBeatSubsystem.h"
#include "Beat/BendsBeatListenerComponent.h"
#include "BendsCore.h"
#include "BendsCoreTags.h"
#include "Engine/World.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(BendsBeatSubsystem)

UBendsBeatSubsystem* UBendsBeatSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	return World ? World->GetSubsystem<UBendsBeatSubsystem>() : nullptr;
}

void UBendsBeatSubsystem::Deinitialize()
{
	Listeners.Reset();
	History.Reset();
	ActionFinished.Clear();
	Super::Deinitialize();
}

int32 UBendsBeatSubsystem::DispatchAction(const FBendsBeatActionContext& Context)
{
	History.Add(Context);

	// 受け取った中で登録・解除されることがあるので、写しで回す
	const TArray<TWeakObjectPtr<UBendsBeatListenerComponent>> Snapshot = Listeners;
	int32 Count = 0;
	for (const TWeakObjectPtr<UBendsBeatListenerComponent>& Weak : Snapshot)
	{
		UBendsBeatListenerComponent* Listener = Weak.Get();
		if (Listener && Listener->Accepts(Context))
		{
			Listener->ReceiveAction(Context);
			++Count;
		}
	}
	Listeners.RemoveAll([](const TWeakObjectPtr<UBendsBeatListenerComponent>& Weak) { return !Weak.IsValid(); });

	UE_LOG(LogBends, Log, TEXT("[BeatAction] %s=%s -> %d listener(s)%s"), *Context.Tag.ToString(), *Context.Param.ToString(), Count,
		Context.bResumed ? TEXT(" (resumed)") : TEXT(""));
	return Count;
}

void UBendsBeatSubsystem::FinishAction(const FGameplayTag& Tag, FName Param)
{
	UE_LOG(LogBends, Log, TEXT("[BeatAction] Finished %s=%s"), *Tag.ToString(), *Param.ToString());
	ActionFinished.Broadcast(Tag, Param);
}

bool UBendsBeatSubsystem::IsWaitableAction(const FGameplayTag& Tag)
{
	return Tag.MatchesTag(BendsCoreTags::TAG_Bends_Action_Sequence_Play)
		|| Tag.MatchesTag(BendsCoreTags::TAG_Bends_Action_Video_Play);
}

void UBendsBeatSubsystem::RegisterListener(UBendsBeatListenerComponent* Listener)
{
	if (!Listener || Listeners.Contains(Listener))
	{
		return;
	}
	Listeners.Add(Listener);

	if (!Listener->ShouldReceiveReplay())
	{
		return;
	}

	// あとから読み込まれた → このエピソードで出たアクションを届け直す
	const TArray<FBendsBeatActionContext> Past = History;
	for (const FBendsBeatActionContext& Context : Past)
	{
		if (Listener->Accepts(Context))
		{
			FBendsBeatActionContext Replay = Context;
			Replay.bReplay = true;
			Listener->ReceiveAction(Replay);
		}
	}
}

void UBendsBeatSubsystem::UnregisterListener(UBendsBeatListenerComponent* Listener)
{
	Listeners.Remove(Listener);
}

void UBendsBeatSubsystem::ClearHistory(FName Episode)
{
	History.RemoveAll([Episode](const FBendsBeatActionContext& Context) { return Context.Episode == Episode; });
}

