// Copyright 2022 wevet works All Rights Reserved.

#include "Line/BendsVoiceSubsystem.h"
#include "Line/BendsLineSubsystem.h"
#include "BendsCore.h"
#include "BendsCoreSettings.h"

#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundClass.h"
#include "Sound/SoundMix.h"
#include "Sound/SoundSubmix.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(BendsVoiceSubsystem)

UBendsVoiceSubsystem* UBendsVoiceSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	return World ? World->GetSubsystem<UBendsVoiceSubsystem>() : nullptr;
}

void UBendsVoiceSubsystem::Deinitialize()
{
	StopAll(false);
	Speakers.Reset();
	LineStarted.Clear();
	LineFinished.Clear();
	ConversationFinished.Clear();
	SpeakerRegistered.Clear();
	SpeakerUnregistered.Clear();

	Super::Deinitialize();
}

#pragma region Speaker
void UBendsVoiceSubsystem::RegisterSpeaker(const FGameplayTag& Speaker, USceneComponent* Emitter, FName Socket)
{
	AActor* Actor = ResolveSpeakerActor(Emitter);
	if (!Speaker.IsValid() || !Actor)
	{
		return;
	}

	const FSpeakerEntry* Existing = Speakers.Find(Speaker);
	if (Existing && Existing->Actor.IsValid() && Existing->Actor.Get() != Actor)
	{
		UE_LOG(LogBends, Warning,
			TEXT("[Voice] Speaker %s is already registered by %s. Replaced by %s."),
			*Speaker.ToString(),
			*GetNameSafe(Existing->Actor.Get()),
			*GetNameSafe(Actor));
	}

	FSpeakerEntry& Entry = Speakers.FindOrAdd(Speaker);
	Entry.Actor = Actor;
	Entry.Emitter = Emitter;
	Entry.Socket = Socket;

	SpeakerRegistered.Broadcast(Speaker, Actor);
}

void UBendsVoiceSubsystem::UnregisterSpeaker(const FGameplayTag& Speaker, USceneComponent* Emitter)
{
	const FSpeakerEntry* Entry = Speakers.Find(Speaker);
	if (Entry && Entry->Emitter.Get() == Emitter)
	{
		Speakers.Remove(Speaker);
		SpeakerUnregistered.Broadcast(Speaker);
	}
}

const UBendsVoiceSubsystem::FSpeakerEntry* UBendsVoiceSubsystem::FindSpeaker(const FGameplayTag& Speaker) const
{
	const FSpeakerEntry* Entry = Speaker.IsValid() ? Speakers.Find(Speaker) : nullptr;
	return (Entry && Entry->Actor.IsValid() && Entry->Emitter.IsValid()) ? Entry : nullptr;
}


AActor* UBendsVoiceSubsystem::GetSpeakerActor(const FGameplayTag& Speaker) const
{
	const FSpeakerEntry* Entry = FindSpeaker(Speaker);
	return Entry ? Entry->Actor.Get() : nullptr;
}

USceneComponent* UBendsVoiceSubsystem::GetSpeakerEmitter(const FGameplayTag& Speaker) const
{
	const FSpeakerEntry* Entry = FindSpeaker(Speaker);
	return Entry ? Entry->Emitter.Get() : nullptr;
}

FGameplayTag UBendsVoiceSubsystem::FindSpeakerTag(const AActor* Actor) const
{
	if (Actor)
	{
		for (const TPair<FGameplayTag, FSpeakerEntry>& Pair : Speakers)
		{
			if (Pair.Value.Actor.Get() == Actor)
			{
				return Pair.Key;
			}
		}
	}
	return FGameplayTag();
}

void UBendsVoiceSubsystem::GetRegisteredSpeakers(TArray<FGameplayTag>& OutSpeakers) const
{
	for (const TPair<FGameplayTag, FSpeakerEntry>& Pair : Speakers)
	{
		if (Pair.Value.Actor.IsValid())
		{
			OutSpeakers.Add(Pair.Key);
		}
	}
}

bool UBendsVoiceSubsystem::IsPlayerSpeaker(const FGameplayTag& Speaker) const
{
	const FSpeakerEntry* Entry = FindSpeaker(Speaker);
	return Entry && IsLocalPlayerActor(Entry->Actor.Get());
}

bool UBendsVoiceSubsystem::IsLocalPlayerActor(const AActor* Actor) const
{
	const APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0);
	return PlayerPawn && Actor == PlayerPawn;
}

#pragma endregion

#pragma region Play
int32 UBendsVoiceSubsystem::PlayBeatLines(FName BeatName, const FBendsVoicePlayParams& Params)
{
	const UBendsLineSubsystem* LineSubsystem = UBendsLineSubsystem::Get(this);
	if (!LineSubsystem)
	{
		return INDEX_NONE;
	}

	TArray<const FBendsLine*> BeatLines;
	LineSubsystem->GetLinesForBeat(BeatName, BeatLines);

	TArray<FName> Ids;
	for (const FBendsLine* Line : BeatLines)
	{
		Ids.Add(Line->LineId);
	}
	return PlayLines(Ids, Params);
}

int32 UBendsVoiceSubsystem::PlayLines(const TArray<FName>& LineIds, const FBendsVoicePlayParams& Params)
{
	UBendsLineSubsystem* LineSubsystem = UBendsLineSubsystem::Get(this);
	if (!LineSubsystem || LineIds.Num() == 0)
	{
		return INDEX_NONE;
	}

	// 別のエピソードの台詞なら、ここで読む
	LineSubsystem->EnsureLines(LineIds);

	const FBendsLine* First = LineSubsystem->FindLine(LineIds[0]);
	if (!First)
	{
		UE_LOG(LogBends, Warning, TEXT("[Voice] Line %s not found."), *LineIds[0].ToString());
		return INDEX_NONE;
	}

	const int32 Id = NextConversationId++;

	// 会話を始めるときの、同じチャンネルのほかの会話の扱い
	ApplyPrevious(Params.Previous, First->Channel, Id);

	FConversation& Conversation = Conversations.Add(Id);
	Conversation.Lines = LineIds;
	Conversation.Channel = First->Channel;
	Conversation.Gap = Params.Gap >= 0.f ? Params.Gap : GetDefault<UBendsCoreSettings>()->LineGap;
	Conversation.Layer = Params.Layer;
	Conversation.StartedAt = GetWorld()->GetTimeSeconds();

	// 最初の台詞にも Start があれば待つ
	if (First->StartTime > 0.f)
	{
		GetWorld()->GetTimerManager().SetTimer(Conversation.Timer,
			FTimerDelegate::CreateUObject(this, &UBendsVoiceSubsystem::PlayNextLine, Id), First->StartTime, false);
	}
	else
	{
		PlayNextLine(Id);
	}
	return Id;
}

void UBendsVoiceSubsystem::PlayNextLine(int32 ConversationId)
{
	FConversation* Conversation = Conversations.Find(ConversationId);
	if (!Conversation || Conversation->bPaused)
	{
		return;
	}

	const UBendsLineSubsystem* LineSubsystem = UBendsLineSubsystem::Get(this);
	++Conversation->Index;

	if (!LineSubsystem || !Conversation->Lines.IsValidIndex(Conversation->Index))
	{
		EndConversation(ConversationId, true);
		return;
	}

	const FName LineId = Conversation->Lines[Conversation->Index];
	const FBendsLine* Line = LineSubsystem->FindLine(LineId);
	if (!Line)
	{
		UE_LOG(LogBends, Warning, TEXT("[Voice] Line %s not found. Skipped."), *LineId.ToString());
		PlayNextLine(ConversationId);
		return;
	}

	// この台詞が始まるときの、同じチャンネルのほかの会話の扱い
	if (Line->Previous != EBendsVoicePrevious::Overlap)
	{
		ApplyPrevious(Line->Previous, Line->Channel, ConversationId);
		Conversation = Conversations.Find(ConversationId);
		if (!Conversation)
		{
			return;
		}
	}

	// 先読みされていなければ、ここで読む（収録前で音声がなければ字幕だけ）
	if (!Line->Voice.IsNull() && !Line->Voice.Get())
	{
		Line->Voice.LoadSynchronous();
	}

	const FSpeakerEntry* Speaker = FindSpeaker(Line->Speaker);
	const bool b2D = !Speaker || IsLocalPlayerActor(Speaker->Actor.Get());

	Conversation->CurrentLine = LineId;
	Conversation->Audio = CreateAudio(*Line, Speaker, b2D, Conversation->Layer);

	const float Duration = Line->ResolveDuration();
	GetWorld()->GetTimerManager().SetTimer(Conversation->Timer,
		FTimerDelegate::CreateUObject(this, &UBendsVoiceSubsystem::HandleLineEnded, ConversationId),
		FMath::Max(Duration, KINDA_SMALL_NUMBER), false);

	// 次の台詞が、この台詞の途中に割り込むなら、その時刻を予約する
	ScheduleInterrupt(ConversationId);

	UpdateDucking();

	FBendsVoiceLineEvent Event;
	Event.ConversationId = ConversationId;
	Event.Line = Line;
	Event.SpeakerActor = Speaker ? Speaker->Actor : nullptr;
	Event.Emitter = Speaker ? Speaker->Emitter : nullptr;
	Event.b2D = b2D;
	Event.Duration = Duration;
	LineStarted.Broadcast(Event);
}

void UBendsVoiceSubsystem::HandleLineEnded(int32 ConversationId)
{
	FConversation* Conversation = Conversations.Find(ConversationId);
	if (!Conversation)
	{
		return;
	}

	GetWorld()->GetTimerManager().ClearTimer(Conversation->InterruptTimer);
	FinishCurrentLine(ConversationId, *Conversation, false);

	// 通知の中で止められていることがある
	Conversation = Conversations.Find(ConversationId);
	if (!Conversation)
	{
		return;
	}

	if (Conversation->bPauseRequested)
	{
		Conversation->bPauseRequested = false;
		Conversation->bPaused = true;
		Conversation->PausedAt = GetWorld()->GetTimeSeconds();
		return;
	}

	// 次の台詞まで待つ時間：Start があればその時刻まで、なければ Gap
	float Wait = 0.f;
	if (const FBendsLine* Next = FindNextLine(*Conversation))
	{
		Wait = Next->StartTime > 0.f ? FMath::Max(0.f, Next->StartTime - GetElapsed(*Conversation)) : Conversation->Gap;
	}

	if (Wait > 0.f)
	{
		GetWorld()->GetTimerManager().SetTimer(Conversation->Timer,
			FTimerDelegate::CreateUObject(this, &UBendsVoiceSubsystem::PlayNextLine, ConversationId), Wait, false);
	}
	else
	{
		PlayNextLine(ConversationId);
	}
}

void UBendsVoiceSubsystem::ScheduleInterrupt(int32 ConversationId)
{
	FConversation* Conversation = Conversations.Find(ConversationId);
	const FBendsLine* Next = Conversation ? FindNextLine(*Conversation) : nullptr;
	if (!Next || Next->StartTime <= 0.f)
	{
		return;
	}

	// 割り込むのは、次の台詞の Previous が Stop か FadeOut のときだけ
	if (Next->Previous != EBendsVoicePrevious::Stop && Next->Previous != EBendsVoicePrevious::FadeOut)
	{
		return;
	}

	const float Delay = Next->StartTime - GetElapsed(*Conversation);
	GetWorld()->GetTimerManager().SetTimer(Conversation->InterruptTimer,
		FTimerDelegate::CreateUObject(this, &UBendsVoiceSubsystem::InterruptLine, ConversationId),
		FMath::Max(Delay, KINDA_SMALL_NUMBER), false);
}

void UBendsVoiceSubsystem::InterruptLine(int32 ConversationId)
{
	FConversation* Conversation = Conversations.Find(ConversationId);
	if (!Conversation || Conversation->CurrentLine.IsNone() || Conversation->bPaused)
	{
		return;
	}

	const FBendsLine* Next = FindNextLine(*Conversation);
	const bool bFadeOut = Next && Next->Previous == EBendsVoicePrevious::FadeOut;

	UE_LOG(LogBends, Log, TEXT("[Voice] %s is interrupted by %s"), *Conversation->CurrentLine.ToString(),
		Next ? *Next->LineId.ToString() : TEXT("None"));

	GetWorld()->GetTimerManager().ClearTimer(Conversation->Timer);
	if (UAudioComponent* Audio = Conversation->Audio.Get())
	{
		if (bFadeOut)
		{
			Audio->FadeOut(GetDefault<UBendsCoreSettings>()->VoiceFadeOutTime, 0.f);
		}
		else
		{
			Audio->Stop();
		}
	}

	FinishCurrentLine(ConversationId, *Conversation, true);
	PlayNextLine(ConversationId);
}

void UBendsVoiceSubsystem::FinishCurrentLine(int32 ConversationId, FConversation& Conversation, bool bInterrupted)
{
	if (Conversation.CurrentLine.IsNone())
	{
		return;
	}

	const FName LineId = Conversation.CurrentLine;
	Conversation.CurrentLine = NAME_None;
	Conversation.Audio.Reset();
	UpdateDucking();

	LineFinished.Broadcast(ConversationId, LineId, bInterrupted);
}

void UBendsVoiceSubsystem::EndConversation(int32 ConversationId, bool bCompleted)
{
	FConversation* Conversation = Conversations.Find(ConversationId);
	if (!Conversation)
	{
		return;
	}

	GetWorld()->GetTimerManager().ClearTimer(Conversation->Timer);
	GetWorld()->GetTimerManager().ClearTimer(Conversation->InterruptTimer);
	const TArray<int32> PausedOthers = Conversation->PausedOthers;

	Conversations.Remove(ConversationId);
	UpdateDucking();
	ConversationFinished.Broadcast(ConversationId, bCompleted);

	// この会話が止めたほかの会話を再開する
	for (const int32 Other : PausedOthers)
	{
		ResumeConversation(Other);
	}
}

float UBendsVoiceSubsystem::GetElapsed(const FConversation& Conversation) const
{
	return static_cast<float>(GetWorld()->GetTimeSeconds() - Conversation.StartedAt);
}

const FBendsLine* UBendsVoiceSubsystem::FindNextLine(const FConversation& Conversation) const
{
	const UBendsLineSubsystem* LineSubsystem = UBendsLineSubsystem::Get(this);
	const int32 NextIndex = Conversation.Index + 1;
	return (LineSubsystem && Conversation.Lines.IsValidIndex(NextIndex)) ? LineSubsystem->FindLine(Conversation.Lines[NextIndex]) : nullptr;
}
#pragma endregion

#pragma region Control
void UBendsVoiceSubsystem::StopConversation(int32 ConversationId, bool bFadeOut)
{
	FConversation* Conversation = Conversations.Find(ConversationId);
	if (!Conversation)
	{
		return;
	}

	GetWorld()->GetTimerManager().ClearTimer(Conversation->Timer);
	GetWorld()->GetTimerManager().ClearTimer(Conversation->InterruptTimer);

	if (UAudioComponent* Audio = Conversation->Audio.Get())
	{
		if (bFadeOut)
		{
			Audio->FadeOut(GetDefault<UBendsCoreSettings>()->VoiceFadeOutTime, 0.f);
		}
		else
		{
			Audio->Stop();
		}
	}

	FinishCurrentLine(ConversationId, *Conversation, true);
	EndConversation(ConversationId, false);
}

void UBendsVoiceSubsystem::PauseConversation(int32 ConversationId)
{
	FConversation* Conversation = Conversations.Find(ConversationId);
	if (!Conversation || Conversation->bPaused)
	{
		return;
	}

	// 止めている間に割り込みが起きないように
	GetWorld()->GetTimerManager().ClearTimer(Conversation->InterruptTimer);

	if (Conversation->CurrentLine.IsNone())
	{
		// 台詞の合間（Gap や Start の待ち）なら、すぐに止める
		GetWorld()->GetTimerManager().ClearTimer(Conversation->Timer);
		Conversation->bPaused = true;
		Conversation->PausedAt = GetWorld()->GetTimeSeconds();
	}
	else
	{
		Conversation->bPauseRequested = true;
	}
}

void UBendsVoiceSubsystem::ResumeConversation(int32 ConversationId)
{
	FConversation* Conversation = Conversations.Find(ConversationId);
	if (!Conversation)
	{
		return;
	}

	Conversation->bPauseRequested = false;
	if (Conversation->bPaused)
	{
		// 止まっていた時間は、台詞の Start に数えない
		Conversation->StartedAt += GetWorld()->GetTimeSeconds() - Conversation->PausedAt;
		Conversation->bPaused = false;
		PlayNextLine(ConversationId);
	}
	else if (!Conversation->CurrentLine.IsNone())
	{
		// 言い終える前に再開された → 割り込みの予約をかけ直す
		ScheduleInterrupt(ConversationId);
	}
}

void UBendsVoiceSubsystem::StopAll(bool bFadeOut)
{
	TArray<int32> Ids;
	Conversations.GetKeys(Ids);
	for (const int32 Id : Ids)
	{
		StopConversation(Id, bFadeOut);
	}
}

void UBendsVoiceSubsystem::ApplyPrevious(EBendsVoicePrevious Previous, EBendsVoiceChannel Channel, int32 ExceptConversationId)
{
	if (Previous == EBendsVoicePrevious::Overlap)
	{
		return;
	}

	TArray<int32> Targets;
	for (const TPair<int32, FConversation>& Pair : Conversations)
	{
		if (Pair.Key != ExceptConversationId && Pair.Value.Channel == Channel && !Pair.Value.bPaused)
		{
			Targets.Add(Pair.Key);
		}
	}

	for (const int32 Id : Targets)
	{
		switch (Previous)
		{
		case EBendsVoicePrevious::FadeOut:
			StopConversation(Id, true);
			break;
		case EBendsVoicePrevious::Stop:
			StopConversation(Id, false);
			break;
		case EBendsVoicePrevious::Pause:
		{
			// すでに止める予定の会話（本筋の一時停止など）は、こちらが止めたことにしない
			const FConversation* Target = Conversations.Find(Id);
			const bool bAlreadyHeld = Target && Target->bPauseRequested;

			PauseConversation(Id);

			// 止めた側の会話が終わったら再開する
			if (!bAlreadyHeld)
			{
				if (FConversation* Owner = Conversations.Find(ExceptConversationId))
				{
					Owner->PausedOthers.AddUnique(Id);
				}
			}
		}

			break;
		default:
			break;
		}
	}
}

bool UBendsVoiceSubsystem::IsChannelSpeaking(EBendsVoiceChannel Channel) const
{
	for (const TPair<int32, FConversation>& Pair : Conversations)
	{
		if (Pair.Value.Channel == Channel && !Pair.Value.CurrentLine.IsNone())
		{
			return true;
		}
	}
	return false;
}
#pragma endregion


#pragma region Audio

UAudioComponent* UBendsVoiceSubsystem::CreateAudio(const FBendsLine& Line, const FSpeakerEntry* Speaker, bool b2D, FName Layer)
{
	USoundBase* Sound = Line.Voice.Get();
	if (!Sound)
	{
		return nullptr;   // 収録前：字幕だけ
	}

	const UBendsCoreSettings* Settings = GetDefault<UBendsCoreSettings>();

	// 加工があればその Sound Class、なければチャンネルの Sound Class
	USoundClass* SoundClass = nullptr;
	if (!Line.Filter.IsNone())
	{
		if (const TSoftObjectPtr<USoundClass>* Found = Settings->FilterSoundClasses.Find(Line.Filter))
		{
			SoundClass = Found->LoadSynchronous();
		}
	}

	if (!SoundClass)
	{
		if (const TSoftObjectPtr<USoundClass>* Found = Settings->ChannelSoundClasses.Find(Line.Channel))
		{
			SoundClass = Found->LoadSynchronous();
		}
	}

	UAudioComponent* Audio = nullptr;
	if (b2D)
	{
		// 再生前に設定を変えるため、作るだけ（再生しない）
		Audio = UGameplayStatics::CreateSound2D(this, Sound, 1.f, 1.f, 0.f, nullptr, false, true);
	}
	else if (USceneComponent* Emitter = Speaker->Emitter.Get())
	{
		Audio = NewObject<UAudioComponent>(Emitter->GetOwner());
		Audio->SetSound(Sound);
		Audio->bAutoDestroy = true;
		Audio->bAllowSpatialization = true;
		Audio->AttenuationSettings = Settings->VoiceAttenuation.LoadSynchronous();
		Audio->SetupAttachment(Emitter, Speaker->Socket);
		Audio->RegisterComponent();
	}

	if (!Audio)
	{
		return nullptr;
	}

	if (SoundClass)
	{
		Audio->SoundClassOverride = SoundClass;
	}

	// 重ねる加工（録音、音声卓など）。台詞の Filter はそのまま、サブミックスへも送る
	if (!Layer.IsNone())
	{
		if (const FBendsLineLayer* LayerSettings = Settings->LineLayers.Find(Layer))
		{
			if (USoundSubmixBase* Submix = LayerSettings->Submix.LoadSynchronous())
			{
				Audio->SetSubmixSend(Submix, 1.f);
			}
		}
		else
		{
			UE_LOG(LogBends, Warning, TEXT("[Voice] LineLayer %s is not in the settings."), *Layer.ToString());
		}
	}

	Audio->Play();
	return Audio;
}

void UBendsVoiceSubsystem::UpdateDucking()
{
	USoundMix* Mix = GetDefault<UBendsCoreSettings>()->MainDuckingMix.LoadSynchronous();
	if (!Mix)
	{
		return;
	}

	const bool bShouldDuck = IsChannelSpeaking(EBendsVoiceChannel::Main);
	if (bShouldDuck && !bDuckingPushed)
	{
		UGameplayStatics::PushSoundMixModifier(this, Mix);
		bDuckingPushed = true;
	}
	else if (!bShouldDuck && bDuckingPushed)
	{
		UGameplayStatics::PopSoundMixModifier(this, Mix);
		bDuckingPushed = false;
	}
}
#pragma endregion


AActor* UBendsVoiceSubsystem::ResolveSpeakerActor(const USceneComponent* Emitter)
{
	AActor* Actor = Emitter ? Emitter->GetOwner() : nullptr;

	// 見た目のアクター（ChildActor）の中のコンポーネントなら、キャラクター本体までたどる
	while (Actor && Actor->GetParentActor())
	{
		Actor = Actor->GetParentActor();
	}
	return Actor;
}

