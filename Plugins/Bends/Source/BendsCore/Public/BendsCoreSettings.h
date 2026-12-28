// Copyright 2022 wevet works All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "GameplayTagContainer.h"
#include "Line/BendsLineTypes.h"
#include "BendsCoreSettings.generated.h"

class UBendsEpisodeDefinition;
class USoundClass;
class USoundMix;
class USoundAttenuation;
class USoundSubmixBase;
class UBendsLookPresetLibrary;

/**
* 台詞に重ねる加工（録音として流すときなど）
*/
USTRUCT(BlueprintType)
struct FBendsLineLayer
{
	GENERATED_BODY()

	// 重ねる加工のサブミックス（録音の質感など）
	UPROPERTY(EditAnywhere, Category = "Voice")
	TSoftObjectPtr<USoundSubmixBase> Submix;
};

/**
* Bends project settings (Project Settings > Bends > Core)
*/
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Core"))
class BENDSCORE_API UBendsCoreSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return TEXT("Bends"); }

	// 本筋。並び順が進む順
	UPROPERTY(Config, EditAnywhere, Category = "Episode")
	TArray<TSoftObjectPtr<UBendsEpisodeDefinition>> Episodes;

	// サブ。並び順に意味はない（保存から探すため、すべてここに並べる）
	UPROPERTY(Config, EditAnywhere, Category = "Episode")
	TArray<TSoftObjectPtr<UBendsEpisodeDefinition>> SubEpisodes;

	// ワールドを開いたときに自動で始める本筋（予約も続きからもないとき）。空なら自動では始めない
	UPROPERTY(Config, EditAnywhere, Category = "Episode", meta = (Categories = "Bends.Episode"))
	FGameplayTag DefaultEpisode;

	// 本筋が完了したら、Episodes の次のエピソードを同じワールドのまま始める
	UPROPERTY(Config, EditAnywhere, Category = "Episode")
	bool bAutoStartNextEpisode = true;

	// 暗転とカットシーンの View（世界を止める、フェードする）
	UPROPERTY(Config, EditAnywhere, Category = "Presentation", meta = (Categories = "Bends.View"))
	FGameplayTag BlackView;

	UPROPERTY(Config, EditAnywhere, Category = "Presentation", meta = (Categories = "Bends.View"))
	FGameplayTag CinematicView;

	// 暗転の出入りの時間（秒）
	UPROPERTY(Config, EditAnywhere, Category = "Presentation", meta = (ClampMin = 0.0))
	float DefaultFadeTime = 0.5f;

	UPROPERTY(Config, EditAnywhere, Category = "Beat|Tag Prefix")
	FString ViewTagPrefix = TEXT("Bends.View");

	UPROPERTY(Config, EditAnywhere, Category = "Beat|Tag Prefix")
	FString ObjectiveTagPrefix = TEXT("Bends.Objective");

	UPROPERTY(Config, EditAnywhere, Category = "Beat|Tag Prefix")
	FString TriggerTagPrefix = TEXT("Bends.Trigger");

	UPROPERTY(Config, EditAnywhere, Category = "Beat|Tag Prefix")
	FString StateTagPrefix = TEXT("Bends.State");

	UPROPERTY(Config, EditAnywhere, Category = "Beat|Tag Prefix")
	FString ActionTagPrefix = TEXT("Bends.Action");

	UPROPERTY(Config, EditAnywhere, Category = "Beat|Tag Prefix")
	FString FlagTagPrefix = TEXT("Bends.Flag");

	// 話者と表情のタグの頭の部分
	UPROPERTY(Config, EditAnywhere, Category = "Lines")
	FString SpeakerTagPrefix = TEXT("Character.Name");

	UPROPERTY(Config, EditAnywhere, Category = "Lines")
	FString ExpressionTagPrefix = TEXT("Bends.Expression");

	/**
	* 音声の置き場所（<Root>/<Episode>/VO_<LineId>）
	* tool 一括割り当てで使う想定
	*/
	UPROPERTY(Config, EditAnywhere, Category = "Lines")
	FString VoiceRootPath = TEXT("/Game/Audio/VO/EN");

	/**
	* Face Animationの置き場所（<Root>/<Episode>/VO_<LineId>）
	* tool 一括割り当てで使う想定
	*/
	UPROPERTY(Config, EditAnywhere, Category = "Lines")
	FString FacialAnimRootPath = TEXT("/Game/Animation/Face");

	// 音声がないときの長さの計算（英語の 1 秒あたりの文字数）
	UPROPERTY(Config, EditAnywhere, Category = "Lines", meta = (ClampMin = 1.0))
	float CharactersPerSecond = 15.f;

	UPROPERTY(Config, EditAnywhere, Category = "Lines", meta = (ClampMin = 0.0))
	float MinLineDuration = 1.5f;

	// チャンネルごとの Sound Class（音量の調整とダッキングの単位）
	UPROPERTY(Config, EditAnywhere, Category = "Voice")
	TMap<EBendsVoiceChannel, TSoftObjectPtr<USoundClass>> ChannelSoundClasses;

	// 加工ごとの Sound Class（Phone、Radio など。送り先のサブミックスで EQ などをかける）
	UPROPERTY(Config, EditAnywhere, Category = "Voice")
	TMap<FName, TSoftObjectPtr<USoundClass>> FilterSoundClasses;

	// 行の LineLayer の名前 → 重ねる加工（Recording、Restored など）
	UPROPERTY(Config, EditAnywhere, Category = "Voice")
	TMap<FName, FBendsLineLayer> LineLayers;

	// 話者の位置から鳴らすときの減衰
	UPROPERTY(Config, EditAnywhere, Category = "Voice")
	TSoftObjectPtr<USoundAttenuation> VoiceAttenuation;

	// Main が鳴っている間に適用する Sound Mix（Ambient などを下げる）
	UPROPERTY(Config, EditAnywhere, Category = "Voice")
	TSoftObjectPtr<USoundMix> MainDuckingMix;

	// Radio.Jam の状態で劣化させる台詞の Filter。プレイヤーの話者の台詞にはかけない。
	// 劣化を焼き込んだ加工（RadioJammed など）は入れない（二重にならないように）
	UPROPERTY(Config, EditAnywhere, Category = "Voice")
	TArray<FName> RadioJamFilters = { TEXT("Radio") };

	// 会話の台詞と台詞の間（秒）
	UPROPERTY(Config, EditAnywhere, Category = "Voice", meta = (ClampMin = 0.0))
	float LineGap = 0.15f;

	// FadeOut で止めるときの時間（秒）
	UPROPERTY(Config, EditAnywhere, Category = "Voice", meta = (ClampMin = 0.0))
	float VoiceFadeOutTime = 0.5f;


	// 字幕：背後の会話と一言を出す距離（cm）
	UPROPERTY(Config, EditAnywhere, Category = "Subtitle", meta = (ClampMin = 0.0))
	float AmbientSubtitleDistance = 1000.f;

	UPROPERTY(Config, EditAnywhere, Category = "Subtitle", meta = (ClampMin = 0.0))
	float BarkSubtitleDistance = 1500.f;

	// 背後の会話の字幕は、メインの字幕が出ていないときだけ出す
	UPROPERTY(Config, EditAnywhere, Category = "Subtitle")
	bool bAmbientOnlyBetweenMain = true;

	// 背後の会話と一言は、視線が通るときだけ出す
	UPROPERTY(Config, EditAnywhere, Category = "Subtitle")
	bool bRequireLineOfSight = false;

	// Main、Ambient、Bark の字幕を同時に出す数
	UPROPERTY(Config, EditAnywhere, Category = "Subtitle", meta = (ClampMin = 1))
	int32 MaxVisibleSubtitles = 2;

	// 距離と視線を判定し直す間隔（秒）
	UPROPERTY(Config, EditAnywhere, Category = "Subtitle", meta = (ClampMin = 0.02))
	float SubtitleEvaluateInterval = 0.1f;

	// 時計の表示：秒を出す（既定値。ゲーム中にオプションで変えられる）
	UPROPERTY(Config, EditAnywhere, Category = "Subtitle|Clock")
	bool bClockShowSeconds = true;

	// 新しく始めたときの世界の時刻（時。22.5 = 22:30）
	UPROPERTY(Config, EditAnywhere, Category = "World Time", meta = (ClampMin = 0.0, ClampMax = 24.0))
	float DefaultWorldTime = 22.f;

	// 世界の時刻の速さ（実時間 1 秒で何秒進むか）。エピソードの定義で上書きできる
	UPROPERTY(Config, EditAnywhere, Category = "World Time", meta = (ClampMin = 0.0))
	float WorldTimeScale = 30.f;

	// 始めたい時間帯まで時刻を進めるのにかける時間（秒）
	UPROPERTY(Config, EditAnywhere, Category = "World Time", meta = (ClampMin = 0.0))
	float TimeSkipDuration = 4.f;

	// 視線の誘導のプリセット。名前が重なったら後ろのものが優先
	UPROPERTY(Config, EditAnywhere, Category = "Look")
	TArray<TSoftObjectPtr<UBendsLookPresetLibrary>> LookPresetLibraries;

	static const UBendsEpisodeDefinition* FindEpisode(const FGameplayTag& Episode);
	static const UBendsEpisodeDefinition* FindNextEpisode(const FGameplayTag& Episode);
	// BeatCode（PR、E1、SQ01 など）で探す（本筋とサブの両方）
	static const UBendsEpisodeDefinition* FindEpisodeByCode(FName Code);

	// 行や台詞の名前（E1_140_03、E2_5_010_01）の頭の BeatCode で探す。いちばん長く合うものを返す（E2 と E2_5 なら E2_5）
	static const UBendsEpisodeDefinition* FindEpisodeByName(FName Name);
};

