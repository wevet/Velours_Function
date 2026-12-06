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

/** 会話を始めるときに、同じチャンネルで流れている会話をどうするか */
UENUM(BlueprintType)
enum class EBendsVoicePrevious : uint8
{
	Overlap,   // そのまま続ける（重なる）
	FadeOut,   // 音量を下げて止める
	Pause,     // 今の台詞を言い終えてから止める（あとで再開できる）
	Stop,      // すぐに止める
};

struct FBendsVoicePlayParams
{
	EBendsVoicePrevious Previous = EBendsVoicePrevious::Overlap;

	// 台詞と台詞の間。負なら設定の値
	float Gap = -1.f;
};

/** 台詞が始まったときの情報（字幕、会話の画面、顔のアニメーションが受け取る） */
struct FBendsVoiceLineEvent
{
	int32 ConversationId = INDEX_NONE;
	const FBendsLine* Line = nullptr;          // 通知の間だけ有効
	TWeakObjectPtr<USceneComponent> Emitter;   // 3D のときの音の出どころ
	bool b2D = false;
	float Duration = 0.f;
};

DECLARE_MULTICAST_DELEGATE_OneParam(FBendsVoiceLineStarted, const FBendsVoiceLineEvent& /*Event*/);
DECLARE_MULTICAST_DELEGATE_ThreeParams(FBendsVoiceLineFinished, int32 /*ConversationId*/, FName /*LineId*/, bool /*bInterrupted*/);
DECLARE_MULTICAST_DELEGATE_TwoParams(FBendsVoiceConversationFinished, int32 /*ConversationId*/, bool /*bCompleted*/);

/**
 * Play dialogue within the world.
 * - Multiple conversations (sequences of dialogue) can be played simultaneously.
 * - If a speaker is registered and is not the player’s character, the dialogue is rendered in 3D from the speaker’s position. Otherwise, it is rendered in 2D.
 * - When starting a conversation, you can specify how conversations on the same channel should be handled (overlay, stop, or pause).
 * - Apply the “Ducking” sound mix while “Main” is playing.
 * Subtitles and facial animations are handled by the party that receives the *OnLineStarted* event.
 */
UCLASS()
class BENDSCORE_API UBendsVoiceSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static UBendsVoiceSubsystem* Get(const UObject* WorldContext);

	// 話者の登録（キャラクターの BeginPlay / EndPlay で呼ぶ）。Socket は Emitter のソケット（頭など）
	void RegisterSpeaker(const FGameplayTag& Speaker, USceneComponent* Emitter, FName Socket = NAME_None);
	void UnregisterSpeaker(const FGameplayTag& Speaker, USceneComponent* Emitter);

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
		TWeakObjectPtr<USceneComponent> Emitter;
		FName Socket;
	};

	struct FConversation
	{
		TArray<FName> Lines;
		int32 Index = INDEX_NONE;
		EBendsVoiceChannel Channel = EBendsVoiceChannel::Main;
		float Gap = 0.f;
		FName CurrentLine;                       // 鳴っている台詞（なければ None）
		TWeakObjectPtr<UAudioComponent> Audio;
		FTimerHandle Timer;
		bool bPauseRequested = false;
		bool bPaused = false;
	};

	void PlayNextLine(int32 ConversationId);
	void HandleLineEnded(int32 ConversationId);
	void FinishCurrentLine(int32 ConversationId, FConversation& Conversation, bool bInterrupted);
	void EndConversation(int32 ConversationId, bool bCompleted);
	void ApplyPrevious(EBendsVoicePrevious Previous, EBendsVoiceChannel Channel);

	const FSpeakerEntry* FindSpeaker(const FGameplayTag& Speaker) const;
	bool IsLocalPlayerEmitter(const USceneComponent* Emitter) const;
	UAudioComponent* CreateAudio(const FBendsLine& Line, const FSpeakerEntry* Speaker, bool b2D);
	void UpdateDucking();

	TMap<int32, FConversation> Conversations;
	TMap<FGameplayTag, FSpeakerEntry> Speakers;
	int32 NextConversationId = 1;
	bool bDuckingPushed = false;

	FBendsVoiceLineStarted LineStarted;
	FBendsVoiceLineFinished LineFinished;
	FBendsVoiceConversationFinished ConversationFinished;
};

