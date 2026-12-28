// Copyright 2022 wevet works All Rights Reserved.

#include "BendsEpisodeImporter.h"
#include "BendsEditor.h"
#include "Beat/BendsBeatTypes.h"
#include "Beat/BendsBeatScript.h"
#include "Beat/BendsChoiceTypes.h"
#include "Beat/BendsBeatEpisodeRule.h"
#include "Line/BendsLineTypes.h"
#include "Notebook/BendsNotebookTypes.h"
#include "Episode/BendsEpisodeDefinition.h"
#include "BendsCoreSettings.h"
#include "World/BendsEnvironmentTypes.h"
#include "Episode/BendsSectionId.h"

#include "AssetRegistry/AssetRegistryModule.h"
#include "EditorFramework/AssetImportData.h"
#include "Engine/DataTable.h"
#include "FileHelpers.h"
#include "GameplayTagContainer.h"
#include "HAL/FileManager.h"
#include "Internationalization/StringTable.h"
#include "Internationalization/StringTableCore.h"
#include "Logging/MessageLog.h"
#include "Misc/FileHelper.h"
#include "Misc/OutputDevice.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "Serialization/Csv/CsvParser.h"

const FName FBendsEpisodeImporter::LogName(TEXT("BendsImport"));

namespace BendsImport
{
	static const TCHAR* DataRoot = TEXT("Data");			// <プロジェクト>/Data/<Part>/Episodes/<Code>/
	static const TCHAR* EpisodesFolder = TEXT("Episodes");
	static const TCHAR* AssetRoot = TEXT("/Game/Bends");	// /Game/Bends/<Part>/Episodes/<Code>/
	static const TCHAR* VoicePrefix = TEXT("VO_");

	// 作るか、今あるものを読む
	template<typename T>
	T* FindOrCreateAsset(const FString& AssetPath, const FString& AssetName, bool& bOutCreated)
	{
		bOutCreated = false;
		const FString PackageName = AssetPath / AssetName;
		const FString ObjectPath = PackageName + TEXT(".") + AssetName;

		if (T* Found = FindObject<T>(nullptr, *ObjectPath))
		{
			return Found;
		}

		if (FPackageName::DoesPackageExist(PackageName))
		{
			return LoadObject<T>(nullptr, *ObjectPath);
		}

		UPackage* Package = CreatePackage(*PackageName);
		Package->FullyLoad();
		T* Asset = NewObject<T>(Package, T::StaticClass(), FName(*AssetName), RF_Public | RF_Standalone | RF_Transactional);
		FAssetRegistryModule::AssetCreated(Asset);
		Asset->MarkPackageDirty();
		bOutCreated = true;
		return Asset;
	}

	// 実行時の確認（LogBends）の警告とエラーを集める
	class FLogCapture : public FOutputDevice
	{
	public:
		TArray<TPair<ELogVerbosity::Type, FString>> Lines;

		virtual void Serialize(const TCHAR* Message, ELogVerbosity::Type Verbosity, const FName& Category) override
		{
			static const FName BendsCategory(TEXT("LogBends"));
			const ELogVerbosity::Type Level = static_cast<ELogVerbosity::Type>(Verbosity & ELogVerbosity::VerbosityMask);
			if (Category == BendsCategory && Level <= ELogVerbosity::Warning)
			{
				Lines.Emplace(Level, Message);
			}
		}
	};

	bool ParseBool(const FString& Value, bool& Out)
	{
		if (Value.Equals(TEXT("TRUE"), ESearchCase::IgnoreCase) || Value == TEXT("1"))
		{
			Out = true;
			return true;
		}
		if (Value.Equals(TEXT("FALSE"), ESearchCase::IgnoreCase) || Value == TEXT("0"))
		{
			Out = false;
			return true;
		}
		return false;
	}

	bool ParseFloat(const FString& Value, float& Out)
	{
		if (!Value.IsNumeric())
		{
			return false;
		}
		Out = FCString::Atof(*Value);
		return true;
	}

	// 時（23.78）か、時刻（23:47、23:47:30）
	bool ParseHours(const FString& Value, float& Out)
	{
		TArray<FString> Parts;
		Value.ParseIntoArray(Parts, TEXT(":"), false);
		if (Parts.Num() <= 1)
		{
			return ParseFloat(Value, Out);
		}
		if (Parts.Num() > 3)
		{
			return false;
		}

		float Hours = 0.f;
		float Scale = 1.f;
		for (const FString& Part : Parts)
		{
			if (!Part.IsNumeric())
			{
				return false;
			}
			Hours += FCString::Atof(*Part) * Scale;
			Scale /= 60.f;
		}
		Out = Hours;
		return true;
	}

	// 短縮形（Prefix の下）か、フルのタグ。None なら空
	bool ParseTag(const FString& Prefix, const FString& Value, FGameplayTag& Out)
	{
		if (Value.Equals(TEXT("None"), ESearchCase::IgnoreCase))
		{
			Out = FGameplayTag();
			return true;
		}

		FGameplayTag Tag;
		if (!Prefix.IsEmpty())
		{
			Tag = FGameplayTag::RequestGameplayTag(FName(*(Prefix + TEXT(".") + Value)), false);
		}
		if (!Tag.IsValid())
		{
			Tag = FGameplayTag::RequestGameplayTag(FName(*Value), false);
		}
		Out = Tag;
		return Tag.IsValid();
	}

	// | 区切りのタグ。None なら空。読めなかったものを OutBad に入れる
	bool ParseTags(const FString& Prefix, const FString& Value, FGameplayTagContainer& Out, FString& OutBad)
	{
		Out.Reset();
		if (Value.Equals(TEXT("None"), ESearchCase::IgnoreCase))
		{
			return true;
		}

		TArray<FString> Parts;
		Value.ParseIntoArray(Parts, TEXT("|"), true);
		for (FString Part : Parts)
		{
			Part.TrimStartAndEndInline();
			FGameplayTag Tag;
			if (ParseTag(Prefix, Part, Tag) && Tag.IsValid())
			{
				Out.AddTag(Tag);
			}
			else
			{
				OutBad = Part;
				return false;
			}
		}
		return true;
	}

}


#pragma region Find
FString FBendsEpisodeImporter::GetSourceDir(const FString& Part)
{
	return FPaths::ProjectDir() / BendsImport::DataRoot / Part / BendsImport::EpisodesFolder;
}

FString FBendsEpisodeImporter::GetAssetRoot(const FString& Part)
{
	return FString(BendsImport::AssetRoot) / Part / BendsImport::EpisodesFolder;
}

TArray<FString> FBendsEpisodeImporter::FindParts()
{
	TArray<FString> Folders;
	IFileManager::Get().FindFiles(Folders, *(FPaths::ProjectDir() / BendsImport::DataRoot / TEXT("Pt*")), false, true);

	TArray<FString> Parts;
	for (const FString& Folder : Folders)
	{
		if (IFileManager::Get().DirectoryExists(*GetSourceDir(Folder)))
		{
			Parts.Add(Folder);
		}
	}
	Parts.Sort();
	return Parts;
}

TArray<FName> FBendsEpisodeImporter::FindEpisodes(const FString& Part)
{
	const FString SourceDir = GetSourceDir(Part);

	TArray<FString> Folders;
	IFileManager::Get().FindFiles(Folders, *(SourceDir / TEXT("*")), false, true);

	// Beats.csv があるフォルダがエピソード。フォルダ名が BeatCode
	TArray<FName> Codes;
	for (const FString& Folder : Folders)
	{
		if (FPaths::FileExists(SourceDir / Folder / TEXT("Beats.csv")))
		{
			Codes.Add(FName(*Folder));
		}
	}
	Codes.Sort(FNameLexicalLess());
	return Codes;
}
#pragma endregion


#pragma region Import
FBendsImportResult FBendsEpisodeImporter::ImportAll()
{
	FBendsImportResult Result;
	BeginImport(TEXT("All"));
	for (const FString& Part : FindParts())
	{
		for (const FName& Code : FindEpisodes(Part))
		{
			ImportEpisode(Part, Code, Result);
		}
	}

	if (Result.Episodes == 0)
	{
		Report(EMessageSeverity::Warning, FString::Printf(TEXT("No episode CSV found under %s"),
			*(FPaths::ProjectDir() / BendsImport::DataRoot / TEXT("Pt*") / BendsImport::EpisodesFolder)),
			Result);
	}

	Finish(Result);
	return Result;
}

FBendsImportResult FBendsEpisodeImporter::ImportPart(const FString& Part)
{
	return ImportEpisodes(Part, FindEpisodes(Part));
}

FBendsImportResult FBendsEpisodeImporter::ImportEpisodes(const FString& Part, const TArray<FName>& Codes)
{
	FBendsImportResult Result;
	BeginImport(Part);
	for (const FName& Code : Codes)
	{
		ImportEpisode(Part, Code, Result);
	}
	Finish(Result);
	return Result;
}

bool FBendsEpisodeImporter::ImportEpisode(const FString& Part, FName Code, FBendsImportResult& Result)
{
	const FString CodeString = Code.ToString();
	const FString SourceDir = GetSourceDir(Part) / CodeString;
	const FString AssetPath = GetAssetRoot(Part) / CodeString;

	Report(EMessageSeverity::Info, FString::Printf(TEXT("[%s] %s -> %s"),
		*CodeString, *FPaths::ConvertRelativePathToFull(SourceDir), *AssetPath), Result);

	auto CsvFile = [&](const TCHAR* Kind) { return SourceDir / FString::Printf(TEXT("%s.csv"), Kind); };
	auto AssetName = [&](const TCHAR* Kind) { return FString::Printf(TEXT("%s_%s"), Kind, *CodeString); };

	TArray<UPackage*> Packages;

	// 1. DataTable（Beats は必須）
	UDataTable* Beats = ImportTable(CsvFile(TEXT("Beats")), AssetPath, AssetName(TEXT("DT_Beats")), 
		FBendsBeatRow::StaticStruct(), 
		true, 
		Packages,
		Result);

	if (!Beats)
	{
		return false;
	}

	UDataTable* Lines = ImportTable(CsvFile(TEXT("Lines")), AssetPath, AssetName(TEXT("DT_Lines")),
		FBendsLineRow::StaticStruct(), 
		false,
		Packages,
		Result);

	UDataTable* Choices = ImportTable(CsvFile(TEXT("Choices")), AssetPath, AssetName(TEXT("DT_Choices")),
		FBendsChoiceRow::StaticStruct(),
		false,
		Packages,
		Result);

	UDataTable* Notebook = ImportTable(CsvFile(TEXT("Notebook")), AssetPath, AssetName(TEXT("DT_Notebook")), 
		FBendsNotebookRow::StaticStruct(),
		false, 
		Packages,
		Result);

	UDataTable* Environment = ImportTable(CsvFile(TEXT("Environment")), AssetPath, AssetName(TEXT("DT_Environment")),
		FBendsEnvironmentRow::StaticStruct(),
		false,
		Packages,
		Result);

	// 2. 音声と顔のアニメーション
	if (Lines)
	{
		AssignLineAssets(Lines, Code, Result);
	}

	// 3. String Table
	UStringTable* Strings = BuildStringTable(AssetPath, AssetName(TEXT("ST_Lines")), Lines, Choices, Notebook, Packages, Result);

	// 4. エピソードの定義（手で設定したものは上書きしない）
	bool bCreated = false;
	UBendsEpisodeDefinition* Definition = BendsImport::FindOrCreateAsset<UBendsEpisodeDefinition>(AssetPath, AssetName(TEXT("DA_Episode")), bCreated);
	if (!Definition)
	{
		Report(EMessageSeverity::Error, FString::Printf(TEXT("[%s] Cannot create DA_Episode_%s"), *CodeString, *CodeString), Result);
		return false;
	}

	Definition->Modify();
	Definition->BeatCode = Code;
	Definition->BeatTable = Beats;
	if (Lines)
	{
		Definition->LineTable = Lines;
	}

	if (Choices)
	{
		Definition->ChoiceTable = Choices;
	}

	if (Notebook)
	{
		Definition->NotebookTable = Notebook;
	}

	if (Environment)
	{
		Definition->EnvironmentTable = Environment;
	}

	if (Strings)
	{
		Definition->LineStringTable = Strings;
	}

	if (!Definition->RuleClass)
	{
		Definition->RuleClass = UBendsBeatEpisodeRule::StaticClass();
	}

	if (!Definition->Episode.IsValid())
	{
		const FGameplayTag Tag = FGameplayTag::RequestGameplayTag(FName(*(TEXT("Bends.Episode.") + CodeString)), false);
		if (Tag.IsValid())
		{
			Definition->Episode = Tag;
		}
		else
		{
			Report(EMessageSeverity::Warning, FString::Printf(TEXT("[%s] Tag Bends.Episode.%s not found. Set Episode by hand."), *CodeString, *CodeString), Result);
		}
	}

	// エピソードの設定（Episode.csv。書いた項目だけ上書きする）
	ApplyEpisodeSettings(CsvFile(TEXT("Episode")), Definition, Code, Result);

	// 進行の表で使うフェーズの数まで Phases を足す（減らさない。Data Layer は手で入れる）
	int32 PhaseCount = 0;
	Beats->ForeachRow<FBendsBeatRow>(TEXT("BendsImport"), [&PhaseCount](const FName& Key, const FBendsBeatRow& Row)
		{
			FBendsSectionId Section;
			if (FBendsSectionId::Parse(Row.Section.ToString(), Section) && Section.IsPhase())
			{
				PhaseCount = FMath::Max(PhaseCount, Section.Number);
			}
		});

	if (Definition->Phases.Num() < PhaseCount)
	{
		const int32 Added = PhaseCount - Definition->Phases.Num();
		Definition->Phases.SetNum(PhaseCount);
		Report(EMessageSeverity::Info, FString::Printf(TEXT("[%s] Added %d phase(s) (now %d). Set their Data Layers by hand."),
			*CodeString, Added, PhaseCount), Result);
	}

	Definition->MarkPackageDirty();
	Packages.AddUnique(Definition->GetPackage());

	if (bCreated)
	{
		Report(EMessageSeverity::Info, FString::Printf(TEXT("[%s] Created DA_Episode_%s. Set Phases, Data Layers and PlayerPawnClass by hand."), *CodeString, *CodeString), Result);
	}

	// 5. 保存
	UEditorLoadingAndSavingUtils::SavePackages(Packages, false);

	// 6. 確認
	Validate(Definition, Beats, Lines, Choices, Environment, Strings, Result);

	++Result.Episodes;
	return true;
}

UDataTable* FBendsEpisodeImporter::ImportTable(const FString& CsvFile,
	const FString& AssetPath, 
	const FString& AssetName,
	UScriptStruct* RowStruct,
	bool bRequired, 
	TArray<UPackage*>& OutPackages, 
	FBendsImportResult& Result)
{
	if (!FPaths::FileExists(CsvFile))
	{
		if (bRequired)
		{
			Report(EMessageSeverity::Error, FString::Printf(TEXT("%s not found"), *CsvFile), Result);
		}
		return nullptr;
	}

	// UTF-8（BOM 付き）か
	TArray<uint8> Bytes;
	if (FFileHelper::LoadFileToArray(Bytes, *CsvFile)
		&& !(Bytes.Num() >= 3 && Bytes[0] == 0xEF && Bytes[1] == 0xBB && Bytes[2] == 0xBF))
	{
		Report(EMessageSeverity::Warning, FString::Printf(TEXT("%s is not UTF-8 with BOM. Japanese text may be broken."), 
			*FPaths::GetCleanFilename(CsvFile)), Result);
	}

	FString Csv;
	if (!FFileHelper::LoadFileToString(Csv, *CsvFile))
	{
		Report(EMessageSeverity::Error, FString::Printf(TEXT("Cannot read %s"), *CsvFile), Result);
		return nullptr;
	}

	bool bCreated = false;
	UDataTable* Table = BendsImport::FindOrCreateAsset<UDataTable>(AssetPath, AssetName, bCreated);
	if (!Table)
	{
		Report(EMessageSeverity::Error, FString::Printf(TEXT("Cannot create %s"), *AssetName), Result);
		return nullptr;
	}

	if (Table->RowStruct && Table->RowStruct != RowStruct)
	{
		Report(EMessageSeverity::Error, FString::Printf(TEXT("%s uses %s, not %s. Delete it and import again."),
			*AssetName, *Table->RowStruct->GetName(), *RowStruct->GetName()), Result);
		return nullptr;
	}

	// 中身だけ入れ替える（参照は切れない）
	Table->Modify();
	Table->RowStruct = RowStruct;
	const TArray<FString> Problems = Table->CreateTableFromCSVString(Csv);
	for (const FString& Problem : Problems)
	{
		// 空のセルは既定の値のまま（enum は空の文字を読めずに問題として返すが、値は既定のまま残る）
		if (Problem.StartsWith(TEXT("Problem assigning string '' to property")))
		{
			continue;
		}
		Report(EMessageSeverity::Warning, FString::Printf(TEXT("%s: %s"), *AssetName, *Problem), Result);
	}

	// エディタの Reimport でも同じ CSV を読めるように
	if (Table->AssetImportData)
	{
		Table->AssetImportData->Update(CsvFile);
	}

	Table->MarkPackageDirty();
	OutPackages.AddUnique(Table->GetPackage());

	Report(EMessageSeverity::Info, FString::Printf(TEXT("%s: %d rows%s"), 
		*AssetName,
		Table->GetRowMap().Num(), 
		bCreated ? TEXT(" (created)") : TEXT("")), Result);
	return Table;
}

void FBendsEpisodeImporter::AssignLineAssets(UDataTable* Lines, FName Code, FBendsImportResult& Result)
{
	const UBendsCoreSettings* Settings = GetDefault<UBendsCoreSettings>();
	const IAssetRegistry& Registry = FAssetRegistryModule::GetRegistry();

	auto MakePath = [&](const FString& Root, const FString& Name)
	{
		return FSoftObjectPath(Root / Code.ToString() / Name + TEXT(".") + Name);
	};

	int32 Voices = 0;
	int32 Faces = 0;
	for (const TPair<FName, uint8*>& Pair : Lines->GetRowMap())
	{
		FBendsLineRow* Row = reinterpret_cast<FBendsLineRow*>(Pair.Value);
		const FString Name = BendsImport::VoicePrefix + Pair.Key.ToString();

		// CSV に書いたものを優先する
		if (Row->Voice.IsNull())
		{
			const FSoftObjectPath Path = MakePath(Settings->VoiceRootPath, Name);
			if (Registry.GetAssetByObjectPath(Path).IsValid())
			{
				Row->Voice = TSoftObjectPtr<USoundBase>(Path);
				++Voices;
			}
		}

		if (Row->FacialAnim.IsNull())
		{
			const FSoftObjectPath Path = MakePath(Settings->FacialAnimRootPath, Name);
			if (Registry.GetAssetByObjectPath(Path).IsValid())
			{
				Row->FacialAnim = TSoftObjectPtr<UAnimSequence>(Path);
				++Faces;
			}
		}
	}

	Report(EMessageSeverity::Info, 
		FString::Printf(TEXT("%s: assigned %d voices, %d facial anims"), *Lines->GetName(), Voices, Faces), Result);
}

UStringTable* FBendsEpisodeImporter::BuildStringTable(
	const FString& AssetPath,
	const FString& AssetName,
	const UDataTable* Lines,
	const UDataTable* Choices,
	const UDataTable* Notebook,
	TArray<UPackage*>& OutPackages,
	FBendsImportResult& Result)
{
	bool bCreated = false;
	UStringTable* Asset = BendsImport::FindOrCreateAsset<UStringTable>(AssetPath, AssetName, bCreated);
	if (!Asset)
	{
		Report(EMessageSeverity::Error, FString::Printf(TEXT("Cannot create %s"), *AssetName), Result);
		return nullptr;
	}

	Asset->Modify();
	FStringTableRef Table = Asset->GetMutableStringTable();
	Table->ClearSourceStrings();

	int32 Count = 0;
	auto Add = [&](const FName& Key, const FString& Text, const FString& DevNotes)
		{
			if (Text.IsEmpty())
			{
				return;
			}

			if (Table->FindEntry(FTextKey(Key.ToString())).IsValid())
			{
				Report(EMessageSeverity::Warning, FString::Printf(TEXT("%s: key %s is duplicated"), *AssetName, *Key.ToString()), Result);
			}

			// 3つ目は開発メモ（翻訳者向け）。各表の Note 列を渡す
			Table->SetSourceString(Key.ToString(), Text, DevNotes);
			++Count;
		};

	if (Lines)
	{
		Lines->ForeachRow<FBendsLineRow>(TEXT("BendsImport"), [&](const FName& Key, const FBendsLineRow& Row) 
			{ 
				Add(Key, Row.Text, Row.Note);
			});
	}

	if (Choices)
	{
		Choices->ForeachRow<FBendsChoiceRow>(TEXT("BendsImport"), [&](const FName& Key, const FBendsChoiceRow& Row) 
			{
				Add(Key, Row.Text, Row.Note); 
			});
	}

	if (Notebook)
	{
		Notebook->ForeachRow<FBendsNotebookRow>(TEXT("BendsImport"), [&](const FName& Key, const FBendsNotebookRow& Row)
			{ 
				Add(Key, Row.Text, Row.Note);
			});
	}

	Asset->MarkPackageDirty();
	OutPackages.AddUnique(Asset->GetPackage());

	Report(EMessageSeverity::Info, FString::Printf(TEXT("%s: %d strings%s"), *AssetName, Count, bCreated ? TEXT(" (created)") : TEXT("")), Result);
	return Asset;
}

void FBendsEpisodeImporter::ApplyEpisodeSettings(const FString& CsvFile, UBendsEpisodeDefinition* Definition, FName Code, FBendsImportResult& Result)
{
	// シートがなければ定義のまま
	if (!Definition || !FPaths::FileExists(CsvFile))
	{
		return;
	}

	const FString CodeString = Code.ToString();

	FString Content;
	if (!FFileHelper::LoadFileToString(Content, *CsvFile))
	{
		Report(EMessageSeverity::Error, FString::Printf(TEXT("[%s] Cannot read %s"), *CodeString, *CsvFile), Result);
		return;
	}

	const FCsvParser Parser(Content);
	const FCsvParser::FRows& Rows = Parser.GetRows();
	if (Rows.Num() < 2)
	{
		Report(EMessageSeverity::Warning, FString::Printf(TEXT("[%s] Episode.csv has no values."), *CodeString), Result);
		return;
	}
	if (Rows.Num() > 2)
	{
		Report(EMessageSeverity::Warning, FString::Printf(TEXT("[%s] Episode.csv has %d rows. Only the first row is used."),
			*CodeString, Rows.Num() - 1), Result);
	}

	// 項目名 → 値（空のセルは入れない = 定義の値を残す）
	TMap<FString, FString> Values;
	for (int32 Index = 0; Index < Rows[0].Num(); ++Index)
	{
		const FString Key = FString(Rows[0][Index]).TrimStartAndEnd();
		const FString Value = Rows[1].IsValidIndex(Index) ? FString(Rows[1][Index]).TrimStartAndEnd() : FString();
		if (!Key.IsEmpty() && !Value.IsEmpty())
		{
			Values.Add(Key, Value);
		}
	}

	const UBendsCoreSettings* Settings = GetDefault<UBendsCoreSettings>();
	const FString& SpeakerPrefix = Settings->SpeakerTagPrefix;
	TArray<FString> Applied;
	FString Value;

	auto Take = [&Values, &Value](const TCHAR* Key) { return Values.RemoveAndCopyValue(Key, Value); };
	auto Bad = [&](const TCHAR* Key, const FString& Detail)
		{
			Report(EMessageSeverity::Error, FString::Printf(TEXT("[%s] Episode.%s '%s' cannot be read (%s). Kept the current value."),
				*CodeString, Key, *Value, *Detail), Result);
		};

	// 本筋かサブか
	if (Take(TEXT("Kind")))
	{
		const UEnum* Enum = StaticEnum<EBendsEpisodeKind>();
		int64 Kind = Enum->GetValueByNameString(Value);
		if (Kind == INDEX_NONE)
		{
			Kind = Enum->GetValueByNameString(Enum->GenerateFullEnumName(*Value));
		}
		if (Kind == INDEX_NONE)
		{
			Bad(TEXT("Kind"), TEXT("Main or Sub"));
		}
		else
		{
			Definition->Kind = static_cast<EBendsEpisodeKind>(Kind);
			Applied.Add(TEXT("Kind"));
		}
	}

	if (Take(TEXT("Origin")))
	{
		FGameplayTag Tag;
		if (BendsImport::ParseTag(SpeakerPrefix, Value, Tag))
		{
			Definition->Origin = Tag;
			Applied.Add(TEXT("Origin"));
		}
		else
		{
			Bad(TEXT("Origin"), TEXT("tag not found"));
		}
	}

	if (Take(TEXT("RequiredEpisodes")))
	{
		FGameplayTagContainer Tags;
		FString BadPart;
		if (BendsImport::ParseTags(TEXT("Bends.Episode"), Value, Tags, BadPart))
		{
			Definition->RequiredEpisodes = Tags;
			Applied.Add(TEXT("RequiredEpisodes"));
		}
		else
		{
			Bad(TEXT("RequiredEpisodes"), FString::Printf(TEXT("episode '%s' not found"), *BadPart));
		}
	}

	if (Take(TEXT("RequiredCondition")))
	{
		FBendsFlagCondition Condition;
		if (Value.Equals(TEXT("None"), ESearchCase::IgnoreCase))
		{
			Definition->RequiredCondition.Reset();
			Applied.Add(TEXT("RequiredCondition"));
		}
		else if (FBendsBeatScript::ParseCondition(Settings->FlagTagPrefix, Value, Condition))
		{
			Definition->RequiredCondition = Value;
			Applied.Add(TEXT("RequiredCondition"));
		}
		else
		{
			Bad(TEXT("RequiredCondition"), TEXT("condition"));
		}
	}

	if (Take(TEXT("ChoiceStyle")))
	{
		FGameplayTag Tag;
		if (BendsImport::ParseTag(TEXT("Bends.Choice.Style"), Value, Tag))
		{
			Definition->ChoiceStyle = Tag;
			Applied.Add(TEXT("ChoiceStyle"));
		}
		else
		{
			Bad(TEXT("ChoiceStyle"), TEXT("tag not found"));
		}
	}

	// 操作する人物と字幕
	if (Take(TEXT("PlayerCharacter")))
	{
		FGameplayTag Tag;
		if (BendsImport::ParseTag(SpeakerPrefix, Value, Tag))
		{
			Definition->PlayerCharacter = Tag;
			Applied.Add(TEXT("PlayerCharacter"));
		}
		else
		{
			Bad(TEXT("PlayerCharacter"), TEXT("tag not found"));
		}
	}

	if (Take(TEXT("HiddenSpeakers")))
	{
		FGameplayTagContainer Tags;
		FString BadPart;
		if (BendsImport::ParseTags(SpeakerPrefix, Value, Tags, BadPart))
		{
			Definition->HiddenSpeakers = Tags;
			Applied.Add(TEXT("HiddenSpeakers"));
		}
		else
		{
			Bad(TEXT("HiddenSpeakers"), FString::Printf(TEXT("speaker '%s' not found"), *BadPart));
		}
	}

	// 時刻と速さ
	FBendsEnvironmentStart& Start = Definition->Environment;

	if (Take(TEXT("bUseStartWindow")))
	{
		if (BendsImport::ParseBool(Value, Start.bUseStartWindow))
		{
			Applied.Add(TEXT("bUseStartWindow"));
		}
		else
		{
			Bad(TEXT("bUseStartWindow"), TEXT("TRUE or FALSE"));
		}
	}

	auto TakeHours = [&](const TCHAR* Key, float& Out)
		{
			if (!Take(Key))
			{
				return;
			}
			float Hours = 0.f;
			if (BendsImport::ParseHours(Value, Hours) && Hours >= 0.f && Hours <= 24.f)
			{
				Out = Hours;
				Applied.Add(Key);
			}
			else
			{
				Bad(Key, TEXT("hours 0-24, e.g. 23.78 or 23:47"));
			}
		};
	TakeHours(TEXT("StartFrom"), Start.StartFrom);
	TakeHours(TEXT("StartTo"), Start.StartTo);

	if (Take(TEXT("WorldTimeScale")))
	{
		if (BendsImport::ParseFloat(Value, Start.WorldTimeScale))
		{
			Applied.Add(TEXT("WorldTimeScale"));
		}
		else
		{
			Bad(TEXT("WorldTimeScale"), TEXT("number"));
		}
	}

	if (Take(TEXT("bFollowOperationClock")))
	{
		if (BendsImport::ParseBool(Value, Start.bFollowOperationClock))
		{
			Applied.Add(TEXT("bFollowOperationClock"));
		}
		else
		{
			Bad(TEXT("bFollowOperationClock"), TEXT("TRUE or FALSE"));
		}
	}

	// メモと、知らない列
	Values.Remove(TEXT("Note"));
	for (const TPair<FString, FString>& Pair : Values)
	{
		Report(EMessageSeverity::Warning, FString::Printf(TEXT("[%s] Episode.csv: unknown column '%s'."), *CodeString, *Pair.Key), Result);
	}

	if (Applied.Num() > 0)
	{
		Report(EMessageSeverity::Info, FString::Printf(TEXT("[%s] Episode settings: %s"),
			*CodeString, *FString::Join(Applied, TEXT(", "))), Result);
	}
}
#pragma endregion


#pragma region Validate
void FBendsEpisodeImporter::Validate(
	const UBendsEpisodeDefinition* Definition,
	const UDataTable* Beats,
	const UDataTable* Lines,
	const UDataTable* Choices, 
	const UDataTable* Environment,
	const UStringTable* Strings, 
	FBendsImportResult& Result)
{
	const FString Code = Definition->BeatCode.ToString();

	// 1. 実行時と同じ確認（進行の表と選択肢）。LogBends の警告とエラーを集める
	BendsImport::FLogCapture Capture;
	GLog->AddOutputDevice(&Capture);

	FBendsBeatScript Script;
	Script.Build(Beats, Definition->BeatCode);
	Script.BuildChoices(Choices, Strings);

	GLog->RemoveOutputDevice(&Capture);

	for (const TPair<ELogVerbosity::Type, FString>& Line : Capture.Lines)
	{
		const int32 Severity = Line.Key <= ELogVerbosity::Error ? EMessageSeverity::Error : EMessageSeverity::Warning;
		Report(Severity, FString::Printf(TEXT("[%s] %s"), *Code, *Line.Value), Result);
	}

	// 2. 表のセクションが定義にあるか
	for (const FBendsSectionId& Section : Script.GetSections())
	{
		if (!Definition->IsValidSection(Section))
		{
			Report(EMessageSeverity::Error,
				FString::Printf(TEXT("[%s] %s is used in the beat table, but the definition has %d phases."),
				*Code, *Section.ToString(), 
					Definition->GetPhaseCount()), Result);
		}
	}

	// 3. 台詞の行と話者
	if (Lines)
	{
		const UBendsCoreSettings* Settings = GetDefault<UBendsCoreSettings>();
		Lines->ForeachRow<FBendsLineRow>(TEXT("BendsImport"), [&](const FName& Key, const FBendsLineRow& Row)
		{
			if (!Row.Beat.IsNone() && !Script.FindBeat(Row.Beat))
			{
				Report(EMessageSeverity::Error, FString::Printf(TEXT("[%s] Line %s: beat %s is not in the beat table."),
					*Code, *Key.ToString(), *Row.Beat.ToString()), Result);
			}

			if (!Row.Speaker.IsNone())
			{
				const FString Full = Settings->SpeakerTagPrefix + TEXT(".") + Row.Speaker.ToString();
				if (!FGameplayTag::RequestGameplayTag(FName(*Full), false).IsValid())
				{
					Report(EMessageSeverity::Warning, FString::Printf(TEXT("[%s] Line %s: speaker tag %s not found."),
						*Code, *Key.ToString(), *Full), Result);
				}
			}

			if (!Row.Expression.IsNone())
			{
				const FString Full = Settings->ExpressionTagPrefix + TEXT(".") + Row.Expression.ToString();
				if (!FGameplayTag::RequestGameplayTag(FName(*Full), false).IsValid())
				{
					Report(EMessageSeverity::Warning, FString::Printf(TEXT("[%s] Line %s: expression tag %s not found."),
						*Code, *Key.ToString(), *Full), Result);
				}
			}
		});
	}

	// 4. 環境の表：行名が進行の表にあるか、値が読めるか
	if (Environment)
	{
		Environment->ForeachRow<FBendsEnvironmentRow>(TEXT("BendsImport"), [&](const FName& Key, const FBendsEnvironmentRow& Row)
			{
				if (!Script.FindBeat(Key))
				{
					Report(EMessageSeverity::Error, FString::Printf(TEXT("[%s] Environment %s: beat %s is not in the beat table."),
						*Code, *Key.ToString(), *Key.ToString()), Result);
				}

				FBendsEnvironmentChange Change;
				TArray<FString> Errors;
				BendsEnvironment::ParseRow(Row, Change, Errors);
				for (const FString& Error : Errors)
				{
					Report(EMessageSeverity::Error, FString::Printf(TEXT("[%s] Environment %s: %s"), *Code, *Key.ToString(), *Error), Result);
				}

				if (Errors.IsEmpty() && Change.IsEmpty())
				{
					Report(EMessageSeverity::Warning, FString::Printf(TEXT("[%s] Environment %s: nothing to change."), *Code, *Key.ToString()), Result);
				}
			});
	}

}
#pragma endregion


#pragma region Report
void FBendsEpisodeImporter::BeginImport(const FString& Title)
{
	// 取り込みごとにページを分ける（前の結果と混ざらないように）
	FMessageLog(LogName).NewPage(FText::FromString(FString::Printf(TEXT("%s  %s"),
		*Title, *FDateTime::Now().ToString(TEXT("%H:%M:%S")))));
}

void FBendsEpisodeImporter::Report(int32 Severity, const FString& Message, FBendsImportResult& Result)
{
	FMessageLog(LogName).Message(static_cast<EMessageSeverity::Type>(Severity), FText::FromString(Message));

	switch (Severity)
	{
	case EMessageSeverity::Error:
		++Result.Errors;
		UE_LOG(LogBendsEditor, Error, TEXT("%s"), *Message);
		break;
	case EMessageSeverity::Warning:
	case EMessageSeverity::PerformanceWarning:
		++Result.Warnings;
		UE_LOG(LogBendsEditor, Warning, TEXT("%s"), *Message);
		break;
	default:
		UE_LOG(LogBendsEditor, Log, TEXT("%s"), *Message);
		break;
	}
}

void FBendsEpisodeImporter::Finish(const FBendsImportResult& Result)
{
	const FString Summary = FString::Printf(TEXT("Imported %d episode(s): %d error(s), %d warning(s)"),
		Result.Episodes, Result.Errors, Result.Warnings);
	UE_LOG(LogBendsEditor, Display, TEXT("%s"), *Summary);

	FMessageLog Log(LogName);
	Log.Info(FText::FromString(Summary));
	if (!IsRunningCommandlet())
	{
		Log.Open(EMessageSeverity::Info, true);
	}
}
#pragma endregion

