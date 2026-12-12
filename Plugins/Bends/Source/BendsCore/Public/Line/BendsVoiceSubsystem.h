// Copyright 2022 wevet works All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "GameplayTagContainer.h"
#include "TimerManager.h"
#include "Line/BendsLineTypes.h"
#include "BendsVoiceSubsystem.generated.h"

class UAudioComponent;
class USceneComponent;



struct FBendsVoicePlayParams
{
	// 会話を始めるときに、同じチャンネルのほかの会話をどうするか（台詞ごとの Previous とは別）
	EBendsVoicePrevious Previous = EBendsVoicePrevious::Overlap;

	// 台詞と台詞の間（秒）。負なら設定の LineGap
	float Gap = -1.f;

	// 重ねる加工（設定の LineLayers の名前。行の LineLayer）。None なら重ねない
	FName Layer;
};



DECLARE_MULTICAST_DELEGATE_OneParam(FBendsVoiceLineStarted, const FBendsVoiceLineEvent& /*Event*/);
DECLARE_MULTICAST_DELEGATE_ThreeParams(FBendsVoiceLineFinished, int32 /*ConversationId*/, FName /*LineId*/, bool /*bInterrupted*/);
DECLARE_MULTICAST_DELEGATE_TwoParams(FBendsVoiceConversationFinished, int32 /*ConversationId*/, bool /*bCompleted*/);
DECLARE_MULTICAST_DELEGATE_TwoParams(FBendsSpeakerRegistered, const FGameplayTag& /*Speaker*/, AActor* /*Actor*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FBendsSpeakerUnregistered, const FGameplayTag& /*Speaker*/);

/**
 * Play dialogue within the world.
 * - Multiple conversations (sequences of dialogue) can be played simultaneously.
 * - If a speaker is registered and is not the player’s character, the dialogue is rendered in 3D from the speaker’s position. Otherwise, it is rendered in 2D.
 * - When starting a conversation, you can specify how conversations on the same channel should be handled (overlay, stop, or pause).
 * - Apply the “Ducking” sound mix while “Main” is playing.
 * Subtitles and facial animations are handled by the party that receives the *OnLineStarted* event.
 * 
 * // 話者のキャラクターを取る
 * if (UBendsVoiceSubsystem* Voice = UBendsVoiceSubsystem::Get(this))
 * {
 *  if (ABasePawn* Emma = Voice->GetSpeakerActor<ABasePawn>(TAG_Character_Name_Emma))
 *	{
 *		// Emma do somthing 
 *  }
 * }

 * // 台詞の開始で、話者のアクターに顔のアニメーションを再生させる
 * Voice->OnLineStarted().AddUObject(this, &ThisClass::HandleLineStarted);
 * void UXXX::HandleLineStarted(const FBendsVoiceLineEvent& Event)
 * {
 *	if (AActor* Speaker = Event.SpeakerActor.Get())
 *	{
 *		// Speaker の顔に Event.Line->FacialAnim を再生する
 *	}
 * }
 */
UCLASS()
class BENDSCORE_API UBendsVoiceSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static UBendsVoiceSubsystem* Get(const UObject* WorldContext);

	void RegisterSpeaker(const FGameplayTag& Speaker, USceneComponent* Emitter, FName Socket = NAME_None);
	void UnregisterSpeaker(const FGameplayTag& Speaker, USceneComponent* Emitter);

	// 話者のアクター
	AActor* GetSpeakerActor(const FGameplayTag& Speaker) const;

	template<typename T>
	T* GetSpeakerActor(const FGameplayTag& Speaker) const { return Cast<T>(GetSpeakerActor(Speaker)); }

	// 話者の音の出どころ
	USceneComponent* GetSpeakerEmitter(const FGameplayTag& Speaker) const;

	// アクターから話者のタグを逆引き（登録されていなければ無効なタグ）
	FGameplayTag FindSpeakerTag(const AActor* Actor) const;

	bool IsSpeakerRegistered(const FGameplayTag& Speaker) const { return FindSpeaker(Speaker) != nullptr; }
	void GetRegisteredSpeakers(TArray<FGameplayTag>& OutSpeakers) const;

	// 話者が今プレイヤーの操作しているキャラクターか
	bool IsPlayerSpeaker(const FGameplayTag& Speaker) const;

	FBendsSpeakerRegistered& OnSpeakerRegistered() { return SpeakerRegistered; }
	FBendsSpeakerUnregistered& OnSpeakerUnregistered() { return SpeakerUnregistered; }

	// 会話を始める。戻り値は会話の番号（失敗なら INDEX_NONE）
	int32 PlayLines(const TArray<FName>& LineIds, const FBendsVoicePlayParams& Params = FBendsVoicePlayParams());

	// 進行の表の行に属する台詞を流す
	int32 PlayBeatLines(FName BeatName, const FBendsVoicePlayParams& Params = FBendsVoicePlayParams());

	void StopConversation(int32 ConversationId, bool bFadeOut = false);
	void PauseConversation(int32 ConversationId);    // 今の台詞を言い終えてから止める
	void ResumeConversation(int32 ConversationId);
	void StopAll(bool bFadeOut = false);

	bool IsConversationActive(int32 ConversationId) const { return Conversations.Contains(ConversationId); }
	bool IsChannelSpeaking(EBendsVoiceChannel Channel) const;

	FBendsVoiceLineStarted& OnLineStarted() { return LineStarted; }
	FBendsVoiceLineFinished& OnLineFinished() { return LineFinished; }
	FBendsVoiceConversationFinished& OnConversationFinished() { return ConversationFinished; }

protected:
	virtual void Deinitialize() override;

private:
	struct FSpeakerEntry
	{
		TWeakObjectPtr<AActor> Actor;
		TWeakObjectPtr<USceneComponent> Emitter;
		FName Socket;
	};

	struct FConversation
	{
		TArray<FName> Lines;
		int32 Index = INDEX_NONE;
		EBendsVoiceChannel Channel = EBendsVoiceChannel::Main;
		float Gap = 0.f;
		FName Layer;
		FName CurrentLine; // 鳴っている台詞（なければ None）
		TWeakObjectPtr<UAudioComponent> Audio;
		FTimerHandle Timer;
		FTimerHandle InterruptTimer; // 次の台詞が割り込む時刻
		double StartedAt = 0.0; // 会話を始めた時刻（台詞の Start の基準）
		double PausedAt = 0.0;
		TArray<int32> PausedOthers; // この会話が Pause で止めたほかの会話（終わったら再開する）
		bool bPauseRequested = false;
		bool bPaused = false;
	};

	bool IsLocalPlayerActor(const AActor* Actor) const;


	void PlayNextLine(int32 ConversationId);
	void HandleLineEnded(int32 ConversationId);
	void ScheduleInterrupt(int32 ConversationId);
	void InterruptLine(int32 ConversationId);
	void FinishCurrentLine(int32 ConversationId, FConversation& Conversation, bool bInterrupted);
	void EndConversation(int32 ConversationId, bool bCompleted);
	void ApplyPrevious(EBendsVoicePrevious Previous, EBendsVoiceChannel Channel, int32 ExceptConversationId);
	float GetElapsed(const FConversation& Conversation) const;
	const FBendsLine* FindNextLine(const FConversation& Conversation) const;
	const FSpeakerEntry* FindSpeaker(const FGameplayTag& Speaker) const;
	UAudioComponent* CreateAudio(const FBendsLine& Line, const FSpeakerEntry* Speaker, bool b2D, FName Layer);
	void UpdateDucking();
	static AActor* ResolveSpeakerActor(const USceneComponent* Emitter);

private:
	FBendsSpeakerRegistered SpeakerRegistered;
	FBendsSpeakerUnregistered SpeakerUnregistered;


	TMap<int32, FConversation> Conversations;
	TMap<FGameplayTag, FSpeakerEntry> Speakers;
	int32 NextConversationId = 1;
	bool bDuckingPushed = false;

	FBendsVoiceLineStarted LineStarted;
	FBendsVoiceLineFinished LineFinished;
	FBendsVoiceConversationFinished ConversationFinished;
};

