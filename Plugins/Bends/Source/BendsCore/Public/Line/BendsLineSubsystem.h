// Copyright 2022 wevet works All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "BendsLineTypes.h"
#include "BendsLineSubsystem.generated.h"

class UDataTable;
class UStringTable;

/**
 * Dialogue Master. Loads the episode's dialogue and retrieves lines based on the LineId or row names in the progression table.
 * - Subtitles: String Table (key = LineId). Returns the text in the current language.
 * - Audio, facial animations: Creates paths based on naming conventions (BendsDialogueSettings)
 */
UCLASS()
class BENDSCORE_API UBendsLineSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static UBendsLineSubsystem* Get(const UObject* WorldContext);

	// エピソードの台詞を読み込む（エピソードを始めるときに呼ぶ）
	bool LoadEpisodeLines(FName EpisodeCode, const TSoftObjectPtr<UDataTable>& LineTable, const TSoftObjectPtr<UStringTable>& StringTable);
	void UnloadEpisodeLines();

	const FBendsLine* FindLine(FName LineId) const;

	// 進行の表の行名に属する台詞（LineId の順）
	void GetLinesForBeat(FName BeatName, TArray<const FBendsLine*>& OutLines) const;

	// 明示した ID の一覧（"PR_L0010|PR_L0020"）から台詞を集める
	void GetLinesByIds(const FString& LineIds, TArray<const FBendsLine*>& OutLines) const;

	// 音声と顔のアニメーションを先に読み込む（暗転の間などに）
	void PreloadBeatAssets(FName BeatName);

	// 今のエピソードで名前を出さない話者。エピソードを始めるときに設定する
	void SetHiddenSpeakers(const FGameplayTagContainer& InHiddenSpeakers)
	{
		HiddenSpeakers = InHiddenSpeakers; 
	}

	// 台詞の話者名の出し方を決める（Default を、エピソードの設定で Name か Hidden にする）
	EBendsSpeakerDisplay ResolveSpeakerDisplay(const FBendsLine& Line) const;

private:
	FText MakeSubtitle(FName LineId, const FBendsLineRow& Row) const;

	FName CurrentEpisode;
	TMap<FName, FBendsLine> Lines;
	TMap<FName, TArray<FName>> LinesByBeat;

	UPROPERTY(Transient)
	TObjectPtr<UStringTable> LoadedStringTable;

	TSharedPtr<struct FStreamableHandle> PreloadHandle;

	FGameplayTagContainer HiddenSpeakers;
};

