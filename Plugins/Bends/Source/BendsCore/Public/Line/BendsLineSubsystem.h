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
 * - 今のエピソードの台詞に加えて、別のエピソードの台詞も追加で読める（EnsureLines。EP2 で EP1 の録音を流すなど）
 */
UCLASS()
class BENDSCORE_API UBendsLineSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static UBendsLineSubsystem* Get(const UObject* WorldContext);

	// 今のエピソードの台詞を読む（前に読んだものはすべて外す）
	bool LoadEpisodeLines(FName EpisodeCode, const TSoftObjectPtr<UDataTable>& LineTable, const TSoftObjectPtr<UStringTable>& StringTable);
	void UnloadEpisodeLines();

	// 台詞がなければ、LineId の頭（E1_140_03 の E1）のエピソードの台詞を追加で読む
	void EnsureLines(const TArray<FName>& LineIds);

	const FBendsLine* FindLine(FName LineId) const;
	void GetLinesForBeat(FName BeatName, TArray<const FBendsLine*>& OutLines) const;
	void GetLinesByIds(const FString& LineIds, TArray<const FBendsLine*>& OutLines) const;
	void PreloadBeatAssets(FName BeatName);

	void SetHiddenSpeakers(const FGameplayTagContainer& InHiddenSpeakers)
	{
		HiddenSpeakers = InHiddenSpeakers;
	}
	EBendsSpeakerDisplay ResolveSpeakerDisplay(const FBendsLine& Line) const;

private:
	// 台詞の表を足す（同じ LineId があれば上書き）
	bool AddEpisodeLines(FName EpisodeCode, const TSoftObjectPtr<UDataTable>& LineTable, const TSoftObjectPtr<UStringTable>& StringTable);
	FText MakeSubtitle(FName LineId, const FBendsLineRow& Row, const UStringTable* StringTable) const;

	FName CurrentEpisode;
	TSet<FName> LoadedEpisodes;

	TMap<FName, FBendsLine> Lines;
	TMap<FName, TArray<FName>> LinesByBeat;

	// 読み込んだ String Table（エピソードごと）。GC されないように持つ
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStringTable>> LoadedStringTables;

	TSharedPtr<struct FStreamableHandle> PreloadHandle;
	FGameplayTagContainer HiddenSpeakers;
};

