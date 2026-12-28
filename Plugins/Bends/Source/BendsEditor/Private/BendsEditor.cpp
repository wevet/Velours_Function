// Copyright 2022 wevet works All Rights Reserved.

#include "BendsEditor.h"
#include "BendsEpisodeImporter.h"
#include "BendsDevSettings.h"
#include "BendsCoreSettings.h"
#include "Episode/BendsEpisodeDefinition.h"

#include "Styling/AppStyle.h"
#include "MessageLogModule.h"
#include "Modules/ModuleManager.h"
#include "ToolMenus.h"

#define LOCTEXT_NAMESPACE "FBendsEditorModule"

DEFINE_LOG_CATEGORY(LogBendsEditor);

void FBendsEditorModule::StartupModule()
{
	FMessageLogModule& MessageLog = FModuleManager::LoadModuleChecked<FMessageLogModule>("MessageLog");
	FMessageLogInitializationOptions Options;
	Options.bShowFilters = true;
	Options.bAllowClear = true;
	MessageLog.RegisterLogListing(FBendsEpisodeImporter::LogName, LOCTEXT("ImportLog", "Bends Import"), Options);

	UToolMenus::RegisterStartupCallback(FSimpleMulticastDelegate::FDelegate::CreateRaw(this, &FBendsEditorModule::RegisterMenus));
}

void FBendsEditorModule::ShutdownModule()
{
	UToolMenus::UnRegisterStartupCallback(this);
	UToolMenus::UnregisterOwner(this);

	if (FModuleManager::Get().IsModuleLoaded("MessageLog"))
	{
		FModuleManager::GetModuleChecked<FMessageLogModule>("MessageLog").UnregisterLogListing(FBendsEpisodeImporter::LogName);
	}
}

void FBendsEditorModule::RegisterMenus()
{
	FToolMenuOwnerScoped OwnerScoped(this);

	UToolMenu* Menu = UToolMenus::Get()->ExtendMenu("LevelEditor.MainMenu.Tools");
	FToolMenuSection& Section = Menu->FindOrAddSection("Bends", LOCTEXT("BendsSection", "Bends"));

	Section.AddMenuEntry(
		"BendsImportAll",
		LOCTEXT("ImportAll", "Import Episode CSVs (All)"),
		LOCTEXT("ImportAllTip", "Import every episode CSV under <Project>/Data/Pt*/Episodes."),
		FSlateIcon(),
		FUIAction(FExecuteAction::CreateLambda([]() { FBendsEpisodeImporter::ImportAll(); })));

	// パートごと（起動したときにあるパート）
	for (const FString& Part : FBendsEpisodeImporter::FindParts())
	{
		Section.AddMenuEntry(
			FName(*(TEXT("BendsImport") + Part)),
			FText::Format(LOCTEXT("ImportPart", "Import Episode CSVs ({0})"), FText::FromString(Part)),
			FText::Format(LOCTEXT("ImportPartTip", "Import every episode CSV under <Project>/Data/{0}/Episodes."), FText::FromString(Part)),
			FSlateIcon(),
			FUIAction(FExecuteAction::CreateLambda([Part]()
				{ 
					FBendsEpisodeImporter::ImportPart(Part);
				})));
	}

	// Play の横：PIE で始めるエピソードを選ぶ
	UToolMenu* PlayBar = UToolMenus::Get()->ExtendMenu("LevelEditor.LevelEditorToolBar.PlayToolBar");
	FToolMenuSection& PlaySection = PlayBar->FindOrAddSection("Play");

	FToolMenuEntry EpisodeEntry = FToolMenuEntry::InitComboButton(
		"BendsPlayEpisode",
		FUIAction(),
		FNewToolMenuDelegate::CreateStatic(&FBendsEditorModule::FillPlayEpisodeMenu),
		TAttribute<FText>::CreateLambda([]()
			{
				const FName Code = GetDefault<UBendsDevSettings>()->PlayEpisode;
				return FText::Format(LOCTEXT("PlayEpisodeLabel", "Episode: {0}"),
					Code.IsNone() ? LOCTEXT("PlayEpisodeDefault", "Default") : FText::FromName(Code));
			}),
		LOCTEXT("PlayEpisodeTip", "PIE で始める本筋のエピソード。Default なら通常どおり（DefaultEpisode など）"),
		FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.Play"));
	EpisodeEntry.StyleNameOverride = "CalloutToolbar";
	PlaySection.AddEntry(EpisodeEntry);
}

void FBendsEditorModule::FillPlayEpisodeMenu(UToolMenu* Menu)
{
	FToolMenuSection& Section = Menu->AddSection("BendsEpisodes", LOCTEXT("EpisodesSection", "Play Episode"));

	auto AddEntry = [&Section](FName Code, const FText& Label)
		{
			Section.AddMenuEntry(
				FName(*(TEXT("BendsPlay_") + (Code.IsNone() ? FString(TEXT("Default")) : Code.ToString()))),
				Label,
				FText::GetEmpty(),
				FSlateIcon(),
				FUIAction(
					FExecuteAction::CreateLambda([Code]()
						{
							UBendsDevSettings* Settings = GetMutableDefault<UBendsDevSettings>();
							Settings->PlayEpisode = Code;
							Settings->SaveConfig();
						}),
					FCanExecuteAction(),
					FIsActionChecked::CreateLambda([Code]()
						{
							return GetDefault<UBendsDevSettings>()->PlayEpisode == Code;
						})),
				EUserInterfaceActionType::RadioButton);
		};

	AddEntry(NAME_None, LOCTEXT("PlayDefault", "Default"));

	for (const TSoftObjectPtr<UBendsEpisodeDefinition>& Entry : GetDefault<UBendsCoreSettings>()->Episodes)
	{
		const UBendsEpisodeDefinition* Definition = Entry.LoadSynchronous();
		if (Definition && Definition->Kind == EBendsEpisodeKind::Main && !Definition->BeatCode.IsNone())
		{
			AddEntry(Definition->BeatCode, FText::Format(LOCTEXT("PlayCode", "{0}  ({1})"),
				FText::FromName(Definition->BeatCode), FText::FromString(Definition->GetName())));
		}
	}
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FBendsEditorModule, BendsEditor)
