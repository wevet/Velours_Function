// Copyright 2022 wevet works All Rights Reserved.

#include "BendsEditor.h"
#include "BendsEpisodeImporter.h"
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
			LOCTEXT("ImportAllTip", "Import every episode CSV under <Project>/Pt*/Data/Episodes."),
			FSlateIcon(),
			FUIAction(FExecuteAction::CreateLambda([]() { FBendsEpisodeImporter::ImportAll(); })));

		// パートごと（起動したときにあるパート）
		for (const FString& Part : FBendsEpisodeImporter::FindParts())
		{
			Section.AddMenuEntry(
				FName(*(TEXT("BendsImport") + Part)),
				FText::Format(LOCTEXT("ImportPart", "Import Episode CSVs ({0})"), FText::FromString(Part)),
				FText::Format(LOCTEXT("ImportPartTip", "Import every episode CSV under <Project>/{0}/Data/Episodes."), FText::FromString(Part)),
				FSlateIcon(),
				FUIAction(FExecuteAction::CreateLambda([Part]() { FBendsEpisodeImporter::ImportPart(Part); })));
		}
	}

#undef LOCTEXT_NAMESPACE
	
IMPLEMENT_MODULE(FBendsEditorModule, BendsEditor)
