// Copyright 2022 wevet works All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "GameplayTagContainer.h"
#include "Line/BendsLineTypes.h"
#include "BendsSubtitleSubsystem.generated.h"

class USceneComponent;
class UBendsOperationClock;

/**
* 表示の候補になっている字幕
*/
struct FBendsSubtitleEntry
{
	int32 Key = INDEX_NONE; 			// 字幕ごとの番号
	int32 ConversationId = INDEX_NONE;
	FName LineId;
	FText Text;
	EBendsVoiceChannel Channel = EBendsVoiceChannel::Main;
	TWeakObjectPtr<USceneComponent> Emitter;
	bool b2D = false;
	float Duration = 0.f;
	double StartTime = 0.0;
	bool bVisible = false;

	FGameplayTag Speaker; // 名前と色は、表示する側で Roster から引く
	EBendsSpeakerDisplay SpeakerDisplay = EBendsSpeakerDisplay::Name;	// 名前の出し方（Name / Hidden / Unknown）

	bool IsOverlay() const { return Channel == EBendsVoiceChannel::Title || Channel == EBendsVoiceChannel::Caption; }
};

DECLARE_MULTICAST_DELEGATE_OneParam(FBendsSubtitleShown, const FBendsSubtitleEntry& /*Entry*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FBendsSubtitleHidden, int32 /*Key*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FBendsClockTextChanged, const FText& /*Text*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FBendsClockVisibilityChanged, bool /*bVisible*/);

/**
 * Determine which of the spoken lines to display as subtitles.
 * - Main: Always. Ambient: Within range, between Main lines. Bark: Within range
 * - Title, Caption: Always (regardless of whether subtitles are on or off)
 * The widgets simply render in response to the OnSubtitleShown and OnSubtitleHidden events.
 */
UCLASS()
class BENDSCORE_API UBendsSubtitleSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	// 聞こえるかの判定を差し替える（Ambient と Bark に使う）。戻り値 true で表示の候補
	using FAudibilityFunc = TFunction<bool(const FBendsSubtitleEntry& /*Entry*/, const FVector& /*ListenerLocation*/)>;

	static UBendsSubtitleSubsystem* Get(const UObject* WorldContext);

	// 字幕のオン・オフ（オプション）。Title と Caption には関係しない
	void SetSubtitlesEnabled(bool bEnabled);
	bool AreSubtitlesEnabled() const { return bSubtitlesEnabled; }

	void SetAudibilityOverride(FAudibilityFunc InFunc) { AudibilityOverride = MoveTemp(InFunc); }

	// 今表示している字幕（ウィジェットを開き直したときなどに使う）
	void GetVisibleSubtitles(TArray<const FBendsSubtitleEntry*>& OutEntries) const;

	FBendsSubtitleShown& OnSubtitleShown() { return SubtitleShown; }
	FBendsSubtitleHidden& OnSubtitleHidden() { return SubtitleHidden; }

	// UTickableWorldSubsystem
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

	// 時計：ルールが今のエピソードの時計を登録する（null で解除）
	void SetClockSource(UBendsOperationClock* Clock);

	// 表示・非表示（行の状態のタグから切り替える）
	void SetClockVisible(bool bVisible);
	bool IsClockVisible() const { return bClockVisible; }

	// 秒を出すか（オプション）
	void SetClockShowSeconds(bool bShow);
	bool IsClockShowingSeconds() const { return bClockShowSeconds; }

	FText GetClockText() const;

	FBendsClockTextChanged& OnClockTextChanged() { return ClockTextChanged; }
	FBendsClockVisibilityChanged& OnClockVisibilityChanged() { return ClockVisibilityChanged; }

private:
	void HandleLineStarted(const FBendsVoiceLineEvent& Event);
	void HandleLineFinished(int32 ConversationId, FName LineId, bool bInterrupted);

	void Evaluate();
	bool IsAudible(const FBendsSubtitleEntry& Entry, const FVector& ListenerLocation, float MaxDistance) const;
	bool GetListenerLocation(FVector& OutLocation) const;
	void SetVisible(FBendsSubtitleEntry& Entry, bool bVisible);

	TArray<FBendsSubtitleEntry> Entries;
	int32 NextKey = 1;
	float EvaluateTimer = 0.f;
	bool bSubtitlesEnabled = true;

	FAudibilityFunc AudibilityOverride;

	FDelegateHandle LineStartedHandle;
	FDelegateHandle LineFinishedHandle;

	FBendsSubtitleShown SubtitleShown;
	FBendsSubtitleHidden SubtitleHidden;

	void HandleClockSecond(int32 TotalSeconds);
	FText FormatOverlayText(const FText& Source) const;

	TWeakObjectPtr<UBendsOperationClock> ClockSource;
	FDelegateHandle ClockSecondHandle;
	bool bClockVisible = false;
	bool bClockShowSeconds = true;

	FBendsClockTextChanged ClockTextChanged;
	FBendsClockVisibilityChanged ClockVisibilityChanged;
};

