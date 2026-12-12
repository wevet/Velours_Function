// Copyright 2022 wevet works All Rights Reserved.

#include "Line/BendsLineSubsystem.h"
#include "BendsCoreSettings.h"
#include "BendsCore.h"
#include "Episode/BendsEpisodeDefinition.h"

#include "Engine/DataTable.h"
#include "Engine/GameInstance.h"
#include "Engine/AssetManager.h"
#include "Internationalization/StringTable.h"
#include "Internationalization/StringTableCore.h"
#include "Sound/SoundBase.h"
#include "Animation/AnimSequence.h"


#include UE_INLINE_GENERATED_CPP_BY_NAME(BendsLineSubsystem)


float FBendsLine::ResolveDuration() const
{
	if (DurationOverride > 0.f)
	{
		return DurationOverride;
	}

	if (const USoundBase* Sound = Voice.Get())
	{
		return Sound->GetDuration();
	}

	// 音声がまだない（収録前）：文字数から計算する
	const UBendsCoreSettings* Settings = GetDefault<UBendsCoreSettings>();
	const float Estimated = Subtitle.ToString().Len() / FMath::Max(1.f, Settings->CharactersPerSecond);
	return FMath::Max(Settings->MinLineDuration, Estimated);
}


UBendsLineSubsystem* UBendsLineSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<UBendsLineSubsystem>() : nullptr;
}


bool UBendsLineSubsystem::LoadEpisodeLines(FName EpisodeCode, const TSoftObjectPtr<UDataTable>& LineTable,
	const TSoftObjectPtr<UStringTable>& StringTable)
{
	UnloadEpisodeLines();
	CurrentEpisode = EpisodeCode;
	return AddEpisodeLines(EpisodeCode, LineTable, StringTable);
}

void UBendsLineSubsystem::UnloadEpisodeLines()
{
	PreloadHandle.Reset();
	Lines.Reset();
	LinesByBeat.Reset();
	LoadedStringTables.Reset();
	LoadedEpisodes.Reset();
	CurrentEpisode = NAME_None;
}

bool UBendsLineSubsystem::AddEpisodeLines(FName EpisodeCode, const TSoftObjectPtr<UDataTable>& LineTable,
	const TSoftObjectPtr<UStringTable>& StringTable)
{
	const UDataTable* Table = LineTable.LoadSynchronous();
	if (!Table || Table->GetRowStruct() != FBendsLineRow::StaticStruct())
	{
		UE_LOG(LogBends, Error, TEXT("[Lines] %s is not a FBendsLineRow table."), *LineTable.ToString());
		return false;
	}

	UStringTable* Strings = StringTable.LoadSynchronous();
	if (Strings)
	{
		LoadedStringTables.AddUnique(Strings);
	}
	else
	{
		UE_LOG(LogBends, Warning, TEXT("[Lines] String table %s not found. Using the source text."), *StringTable.ToString());
	}

	LoadedEpisodes.Add(EpisodeCode);
	const UBendsCoreSettings* Settings = GetDefault<UBendsCoreSettings>();
	int32 Count = 0;

	Table->ForeachRow<FBendsLineRow>(TEXT("BendsLines"), [&](const FName& RowName, const FBendsLineRow& Row)
		{
			FBendsLine& Line = Lines.Add(RowName);
			Line.LineId = RowName;
			Line.Beat = Row.Beat;
			Line.DurationOverride = Row.Duration;
			Line.Subtitle = MakeSubtitle(RowName, Row, Strings);

			if (!Row.Speaker.IsNone())
			{
				const FString Full = Settings->SpeakerTagPrefix + TEXT(".") + Row.Speaker.ToString();
				Line.Speaker = FGameplayTag::RequestGameplayTag(FName(*Full), false);
				if (!Line.Speaker.IsValid())
				{
					UE_LOG(LogBends, Warning, TEXT("[Lines] %s: speaker tag %s not found."), *RowName.ToString(), *Full);
				}
			}

			if (!Row.Expression.IsNone())
			{
				const FString Full = Settings->ExpressionTagPrefix + TEXT(".") + Row.Expression.ToString();
				Line.Expression = FGameplayTag::RequestGameplayTag(FName(*Full), false);
			}

			Line.Voice = Row.Voice;
			Line.FacialAnim = Row.FacialAnim;
			Line.Channel = Row.Channel;
			Line.Filter = Row.Filter;
			Line.Previous = Row.Previous;
			Line.StartTime = Row.Start;
			Line.SpeakerDisplay = Row.SpeakerDisplay;

			if (!Row.Beat.IsNone())
			{
				LinesByBeat.FindOrAdd(Row.Beat).AddUnique(RowName);
			}
			++Count;
		});

	// 同じ行の台詞は LineId の順に流す
	for (TPair<FName, TArray<FName>>& Pair : LinesByBeat)
	{
		Pair.Value.Sort([](const FName& A, const FName& B) { return A.LexicalLess(B); });
	}

	UE_LOG(LogBends, Log, TEXT("[Lines] Loaded %d lines for %s."), Count, *EpisodeCode.ToString());
	return true;
}

void UBendsLineSubsystem::EnsureLines(const TArray<FName>& LineIds)
{
	for (const FName& LineId : LineIds)
	{
		if (Lines.Contains(LineId))
		{
			continue;
		}

		// LineId の頭がエピソードのコード（E1_140_03 → E1）
		FString Code;
		if (!LineId.ToString().Split(TEXT("_"), &Code, nullptr))
		{
			continue;
		}

		const FName EpisodeCode(*Code);
		if (LoadedEpisodes.Contains(EpisodeCode))
		{
			continue; // 読んだのに無い → FindLine で警告が出る
		}

		const UBendsEpisodeDefinition* Definition = UBendsCoreSettings::FindEpisodeByCode(EpisodeCode);
		if (!Definition)
		{
			UE_LOG(LogBends, Warning, TEXT("[Lines] Episode %s for %s is not in the settings."), *Code, *LineId.ToString());
			LoadedEpisodes.Add(EpisodeCode); // 何度も探さない
			continue;
		}

		UE_LOG(LogBends, Log, TEXT("[Lines] Loading lines of %s for %s."), *Code, *LineId.ToString());
		AddEpisodeLines(EpisodeCode, Definition->LineTable, Definition->LineStringTable);
	}
}

FText UBendsLineSubsystem::MakeSubtitle(FName LineId, const FBendsLineRow& Row, const UStringTable* StringTable) const
{
	if (StringTable)
	{
		const FString Key = LineId.ToString();

		// キーがなければ、原文に戻す
		if (StringTable->GetStringTable()->FindEntry(FTextKey(Key)).IsValid())
		{
			return FText::FromStringTable(StringTable->GetStringTableId(), Key);
		}
		UE_LOG(LogBends, Warning, TEXT("[Lines] %s is not in the string table."), *Key);
	}
	return FText::FromString(Row.Text);
}



const FBendsLine* UBendsLineSubsystem::FindLine(FName LineId) const
{
	return Lines.Find(LineId);
}

void UBendsLineSubsystem::GetLinesForBeat(FName BeatName, TArray<const FBendsLine*>& OutLines) const
{
	if (const TArray<FName>* Ids = LinesByBeat.Find(BeatName))
	{
		for (const FName& Id : *Ids)
		{
			if (const FBendsLine* Line = Lines.Find(Id))
			{
				OutLines.Add(Line);
			}
		}
	}
}

void UBendsLineSubsystem::GetLinesByIds(const FString& LineIds, TArray<const FBendsLine*>& OutLines) const
{
	TArray<FString> Ids;
	LineIds.ParseIntoArray(Ids, TEXT("|"), true);
	for (const FString& Id : Ids)
	{
		if (const FBendsLine* Line = Lines.Find(FName(*Id.TrimStartAndEnd())))
		{
			OutLines.Add(Line);
		}
		else
		{
			UE_LOG(LogBends, Warning, TEXT("[Lines] LineId %s not found."), *Id);
		}
	}
}

void UBendsLineSubsystem::PreloadBeatAssets(FName BeatName)
{
	TArray<const FBendsLine*> BeatLines;
	GetLinesForBeat(BeatName, BeatLines);

	TArray<FSoftObjectPath> Paths;
	for (const FBendsLine* Line : BeatLines)
	{
		if (!Line->Voice.IsNull())
		{
			Paths.Add(Line->Voice.ToSoftObjectPath());
		}

		if (!Line->FacialAnim.IsNull())
		{
			Paths.Add(Line->FacialAnim.ToSoftObjectPath());
		}
	}

	// 前の行の先読みは不要になるので、新しいハンドルに置き換える（読み込んだものは、ハンドルがある間は消えない）
	PreloadHandle.Reset();
	if (Paths.Num() > 0)
	{
		PreloadHandle = UAssetManager::GetStreamableManager().RequestAsyncLoad(Paths, FStreamableDelegate());
	}
}

EBendsSpeakerDisplay UBendsLineSubsystem::ResolveSpeakerDisplay(const FBendsLine& Line) const
{
	if (Line.SpeakerDisplay != EBendsSpeakerDisplay::Default)
	{
		return Line.SpeakerDisplay;
	}
	if (!Line.Speaker.IsValid())
	{
		return EBendsSpeakerDisplay::Hidden;
	}
	return HiddenSpeakers.HasTagExact(Line.Speaker) ? EBendsSpeakerDisplay::Hidden : EBendsSpeakerDisplay::Name;
}


