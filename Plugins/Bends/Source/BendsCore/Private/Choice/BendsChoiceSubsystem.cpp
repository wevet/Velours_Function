// Copyright 2022 wevet works All Rights Reserved.

#include "Choice/BendsChoiceSubsystem.h"
#include "Episode/BendsEpisodeSubsystem.h"
#include "Episode/BendsEpisodeRule.h"
#include "Episode/BendsEpisodeDefinition.h"
#include "BendsCore.h"
#include "BendsCoreTags.h"
#include "Engine/World.h"
#include "TimerManager.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(BendsChoiceSubsystem)

UBendsChoiceSubsystem* UBendsChoiceSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	return World ? World->GetSubsystem<UBendsChoiceSubsystem>() : nullptr;
}

bool UBendsChoiceSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UBendsChoiceSubsystem::Deinitialize()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(TimeoutHandle);
	}
	ActiveCallback.Unbind();
	ActiveHandle = INDEX_NONE;
	Super::Deinitialize();
}

int32 UBendsChoiceSubsystem::ShowChoices(const FBendsChoiceRequest& Request, FBendsChoiceCallback Callback)
{
	// 今出ているものは取り消す
	if (IsActive())
	{
		FBendsChoiceResult Cancelled;
		Cancelled.bCancelled = true;
		Finish(Cancelled);
	}

	ActiveRequest = Request;
	if (ActiveRequest.bAutoLayout)
	{
		AssignAutoSlots(ActiveRequest.Options);
	}
	ActiveRequest.Style = ResolveStyle(this, ActiveRequest.Style);
	ActiveCallback = MoveTemp(Callback);
	ActiveHandle = NextHandle++;
	const int32 Handle = ActiveHandle;

	const bool bHasVisible = ActiveRequest.Options.ContainsByPredicate(
		[](const FBendsChoiceOption& Option) { return Option.Slot != EBendsChoiceSlot::Timeout; });

	UE_LOG(LogBends, Log, TEXT("[Choice] Show %d options (%s)"), ActiveRequest.Options.Num(), *ActiveRequest.Style.ToString());

	// 画面に出す選択肢がなければ、時間切れとして扱う
	if (!bHasVisible)
	{
		UE_LOG(LogBends, Warning, TEXT("[Choice] No visible options. Treated as timeout."));
		HandleTimeout();
		return Handle;
	}

	if (ActiveRequest.TimeLimit > 0.f)
	{
		GetWorld()->GetTimerManager().SetTimer(TimeoutHandle, this, &ThisClass::HandleTimeout, ActiveRequest.TimeLimit, false);
	}

	ChoiceShown.Broadcast(ActiveRequest);
	return Handle;
}

void UBendsChoiceSubsystem::SelectIndex(int32 Index)
{
	if (!IsActive() || !ActiveRequest.Options.IsValidIndex(Index)
		|| ActiveRequest.Options[Index].Slot == EBendsChoiceSlot::Timeout)
	{
		return;
	}

	FBendsChoiceResult Result;
	Result.Id = ActiveRequest.Options[Index].Id;
	UE_LOG(LogBends, Log, TEXT("[Choice] Selected %s"), *Result.Id.ToString());
	Finish(Result);
}

void UBendsChoiceSubsystem::Select(FName Id)
{
	SelectIndex(ActiveRequest.Options.IndexOfByPredicate([Id](const FBendsChoiceOption& Option) { return Option.Id == Id; }));
}

void UBendsChoiceSubsystem::CancelChoices(int32 Handle)
{
	if (!IsActive() || Handle != ActiveHandle)
	{
		return;
	}

	FBendsChoiceResult Result;
	Result.bCancelled = true;
	Finish(Result);
}

float UBendsChoiceSubsystem::GetTimeRemaining() const
{
	const UWorld* World = GetWorld();
	return (World && IsActive()) ? World->GetTimerManager().GetTimerRemaining(TimeoutHandle) : 0.f;
}

void UBendsChoiceSubsystem::HandleTimeout()
{
	if (!IsActive())
	{
		return;
	}

	FBendsChoiceResult Result;
	Result.bTimeout = true;
	if (const FBendsChoiceOption* Timeout = ActiveRequest.Options.FindByPredicate(
		[](const FBendsChoiceOption& Option) { return Option.Slot == EBendsChoiceSlot::Timeout; }))
	{
		Result.Id = Timeout->Id;
	}

	UE_LOG(LogBends, Log, TEXT("[Choice] Timeout %s"), *Result.Id.ToString());
	Finish(Result);
}

void UBendsChoiceSubsystem::Finish(const FBendsChoiceResult& Result)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(TimeoutHandle);
	}

	// 先に状態を空にする（コールバックの中で次の選択肢を出せるように）
	FBendsChoiceCallback Callback = MoveTemp(ActiveCallback);
	ActiveCallback.Unbind();
	ActiveHandle = INDEX_NONE;

	ChoiceHidden.Broadcast();
	Callback.ExecuteIfBound(Result);
}

void UBendsChoiceSubsystem::AssignAutoSlots(TArray<FBendsChoiceOption>& Options)
{
	TArray<FBendsChoiceOption*> Visible;
	for (FBendsChoiceOption& Option : Options)
	{
		if (Option.Slot != EBendsChoiceSlot::Timeout)
		{
			Visible.Add(&Option);
		}
	}

	// 1 択：下 / 2 択：上下 / 3 択：上左右 / 4 択：十字
	static const EBendsChoiceSlot Layout1[] = { EBendsChoiceSlot::Down };
	static const EBendsChoiceSlot Layout2[] = { EBendsChoiceSlot::Up, EBendsChoiceSlot::Down };
	static const EBendsChoiceSlot Layout3[] = { EBendsChoiceSlot::Up, EBendsChoiceSlot::Left, EBendsChoiceSlot::Right };
	static const EBendsChoiceSlot Layout4[] = { EBendsChoiceSlot::Up, EBendsChoiceSlot::Left, EBendsChoiceSlot::Right, EBendsChoiceSlot::Down };
	static const EBendsChoiceSlot* Layouts[] = { nullptr, Layout1, Layout2, Layout3, Layout4 };

	const int32 Count = FMath::Min(Visible.Num(), 4);
	if (Visible.Num() > 4)
	{
		UE_LOG(LogBends, Warning, TEXT("[Choice] %d options. Only 4 can be shown."), Visible.Num());
	}
	for (int32 Index = 0; Index < Count; ++Index)
	{
		Visible[Index]->Slot = Layouts[Count][Index];
	}
}

FGameplayTag UBendsChoiceSubsystem::ResolveStyle(const UObject* WorldContext, const FGameplayTag& Requested)
{
	if (Requested.IsValid())
	{
		return Requested;
	}

	const UBendsEpisodeRule* Rule = UBendsEpisodeSubsystem::FindActiveRule(WorldContext);
	const UBendsEpisodeDefinition* Definition = Rule ? Rule->GetDefinition() : nullptr;
	if (Definition && Definition->ChoiceStyle.IsValid())
	{
		return Definition->ChoiceStyle;
	}
	return (Rule && Rule->IsSubEpisode()) ? BendsCoreTags::TAG_Bends_Choice_Style_Sub : BendsCoreTags::TAG_Bends_Choice_Style_Main;
}

