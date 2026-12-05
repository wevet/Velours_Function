// Copyright 2022 wevet works All Rights Reserved.

#include "Dialogue/BendsLineSubsystem.h"
#include "Dialogue/BendsDialogueSettings.h"
#include "BendsDialogue.h"
#include "Engine/DataTable.h"
#include "Engine/GameInstance.h"
#include "Engine/AssetManager.h"
#include "Internationalization/StringTable.h"
#include "Internationalization/StringTableCore.h"
#include "Sound/SoundBase.h"
#include "Animation/AnimSequence.h"

#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/StreamableManager.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(BendsLineSubsystem)

namespace BendsLines
{
	// アセットがあれば、そのパスを返す。なければ空（収録前など）
	FSoftObjectPath FindExisting(const FString& Path)
	{
		const FSoftObjectPath ObjectPath(Path);
		const IAssetRegistry& Registry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry")).Get();
		return Registry.GetAssetByObjectPath(ObjectPath).IsValid() ? ObjectPath : FSoftObjectPath();
	}
}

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
	const UBendsDialogueSettings* Settings = GetDefault<UBendsDialogueSettings>();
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

	const UDataTable* Table = LineTable.LoadSynchronous();
	if (!Table || Table->GetRowStruct() != FBendsLineRow::StaticStruct())
	{
		UE_LOG(LogBendsDialogue, Error, TEXT("[Lines] %s is not a FBendsLineRow table."), *LineTable.ToString());
		return false;
	}

	LoadedStringTable = StringTable.LoadSynchronous();
	if (!LoadedStringTable)
	{
		UE_LOG(LogBendsDialogue, Warning, TEXT("[Lines] String table %s not found. Using the source text."), *StringTable.ToString());
	}

	CurrentEpisode = EpisodeCode;
	const UBendsDialogueSettings* Settings = GetDefault<UBendsDialogueSettings>();
	const FString Code = EpisodeCode.ToString();

	Table->ForeachRow<FBendsLineRow>(TEXT("BendsLines"), [&](const FName& RowName, const FBendsLineRow& Row)
	{
		FBendsLine& Line = Lines.Add(RowName);
		Line.LineId = RowName;
		Line.Beat = Row.Beat;
		Line.DurationOverride = Row.Duration;
		Line.Subtitle = MakeSubtitle(RowName, Row);

		if (!Row.Speaker.IsNone())
		{
			const FString Full = Settings->SpeakerTagPrefix + TEXT(".") + Row.Speaker.ToString();
			Line.Speaker = FGameplayTag::RequestGameplayTag(FName(*Full), false);
			if (!Line.Speaker.IsValid())
			{
				UE_LOG(LogBendsDialogue, Warning, TEXT("[Lines] %s: speaker tag %s not found."), *RowName.ToString(), *Full);
			}
		}

		if (!Row.Expression.IsNone())
		{
			const FString Full = Settings->ExpressionTagPrefix + TEXT(".") + Row.Expression.ToString();
			Line.Expression = FGameplayTag::RequestGameplayTag(FName(*Full), false);
		}

		// 命名規則：<Root>/<Episode>/VO_<LineId>.VO_<LineId>
		const FString VoiceName = TEXT("VO_") + RowName.ToString();
		Line.Voice = TSoftObjectPtr<USoundBase>(BendsLines::FindExisting(
			FString::Printf(TEXT("%s/%s/%s.%s"), *Settings->VoiceRootPath, *Code, *VoiceName, *VoiceName)));

		const FString FaceName = TEXT("FA_") + RowName.ToString();
		Line.FacialAnim = TSoftObjectPtr<UAnimSequence>(BendsLines::FindExisting(
			FString::Printf(TEXT("%s/%s/%s.%s"), *Settings->FacialAnimRootPath, *Code, *FaceName, *FaceName)));

		if (!Row.Beat.IsNone())
		{
			LinesByBeat.FindOrAdd(Row.Beat).Add(RowName);
		}
	});

	// 同じ行の台詞は LineId の順に流す
	for (TPair<FName, TArray<FName>>& Pair : LinesByBeat)
	{
		Pair.Value.Sort([](const FName& A, const FName& B) { return A.LexicalLess(B); });
	}

	UE_LOG(LogBendsDialogue, Log, TEXT("[Lines] Loaded %d lines for %s."), Lines.Num(), *Code);
	return true;
}

void UBendsLineSubsystem::UnloadEpisodeLines()
{
	PreloadHandle.Reset();
	Lines.Reset();
	LinesByBeat.Reset();
	LoadedStringTable = nullptr;
	CurrentEpisode = NAME_None;
}

FText UBendsLineSubsystem::MakeSubtitle(FName LineId, const FBendsLineRow& Row) const
{
	if (LoadedStringTable)
	{
		const FName TableId = LoadedStringTable->GetStringTableId();
		const FString Key = LineId.ToString();

		// キーがなければ、原文に戻す
		if (LoadedStringTable->GetStringTable()->FindEntry(FTextKey(Key)).IsValid())
		{
			return FText::FromStringTable(TableId, Key);
		}
		UE_LOG(LogBendsDialogue, Warning, TEXT("[Lines] %s is not in the string table."), *Key);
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
			UE_LOG(LogBendsDialogue, Warning, TEXT("[Lines] LineId %s not found."), *Id);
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

