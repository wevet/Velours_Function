// Copyright 2022 wevet works All Rights Reserved.

#include "World/BendsEnvironmentSubsystem.h"
#include "Episode/BendsEpisodeSubsystem.h"
#include "Episode/BendsEpisodeDefinition.h"
#include "Progress/BendsProgressSubsystem.h"
#include "BendsCore.h"
#include "Engine/DataTable.h"
#include "Engine/World.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(BendsEnvironmentSubsystem)

UBendsEnvironmentSubsystem* UBendsEnvironmentSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	return World ? World->GetSubsystem<UBendsEnvironmentSubsystem>() : nullptr;
}

void UBendsEnvironmentSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	// エピソードが始まる前に登録しておく（始まりの通知は、最初の行に入るより前に来る）
	if (UBendsEpisodeSubsystem* Episodes = Collection.InitializeDependency<UBendsEpisodeSubsystem>())
	{
		StartedHandle = Episodes->OnEpisodeStarted().AddUObject(this, &ThisClass::HandleEpisodeStarted);
	}
}

void UBendsEnvironmentSubsystem::Deinitialize()
{
	if (UBendsEpisodeSubsystem* Episodes = UBendsEpisodeSubsystem::Get(this))
	{
		Episodes->OnEpisodeStarted().Remove(StartedHandle);
	}
	EnvironmentChanged.Clear();
	Super::Deinitialize();
}

void UBendsEnvironmentSubsystem::HandleEpisodeStarted(UBendsEpisodeRule* Rule)
{
	// 進行が持っている環境に合わせる。
	// ふつうに始めたときは今と同じなので何もしない。やり直し・続きからのときは、チェックポイントの環境に戻る
	if (const UBendsProgressSubsystem* Progress = UBendsProgressSubsystem::Get(this))
	{
		SetState(Progress->GetEnvironment(), 0.f);
	}
}

void UBendsEnvironmentSubsystem::ApplyBeat(const UBendsEpisodeDefinition* Definition, FName Beat)
{
	if (!Definition || Definition->EnvironmentTable.IsNull())
	{
		return;
	}

	const UDataTable* Table = Definition->EnvironmentTable.LoadSynchronous();
	const FBendsEnvironmentRow* Row = Table ? Table->FindRow<FBendsEnvironmentRow>(Beat, TEXT("BendsEnvironment"), false) : nullptr;
	if (!Row)
	{
		return; // この行には環境の行がない
	}

	FBendsEnvironmentChange Change;
	TArray<FString> Errors;
	BendsEnvironment::ParseRow(*Row, Change, Errors);
	for (const FString& Error : Errors)
	{
		UE_LOG(LogBends, Warning, TEXT("[Environment] %s: %s"), *Beat.ToString(), *Error);
	}

	FBendsEnvironmentState NewState = State;
	NewState.Apply(Change);
	if (NewState.Equals(State))
	{
		return;
	}

	State = NewState;
	UE_LOG(LogBends, Log, TEXT("[Environment] %s"), *Beat.ToString());
	Commit(Change.TransitionTime);
}

void UBendsEnvironmentSubsystem::SetState(const FBendsEnvironmentState& NewState, float TransitionTime)
{
	if (NewState.Equals(State))
	{
		return;
	}
	State = NewState;
	Commit(TransitionTime);
}

void UBendsEnvironmentSubsystem::Commit(float TransitionTime)
{
	// 保存に入るように、進行にも書いておく
	if (UBendsProgressSubsystem* Progress = UBendsProgressSubsystem::Get(this))
	{
		Progress->SetEnvironment(State);
	}

	UE_LOG(LogBends, Log, TEXT("[Environment] %s (%.1fs)"), *State.ToString(), TransitionTime);
	EnvironmentChanged.Broadcast(State, TransitionTime);
}

