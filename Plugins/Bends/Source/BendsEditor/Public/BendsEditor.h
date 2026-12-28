// Copyright 2022 wevet works All Rights Reserved.

#pragma once

#include "Modules/ModuleManager.h"
#include "Logging/LogMacros.h"

BENDSEDITOR_API DECLARE_LOG_CATEGORY_EXTERN(LogBendsEditor, Log, All);

class FBendsEditorModule : public IModuleInterface
{
public:

	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

private:
	void RegisterMenus();

	static void FillPlayEpisodeMenu(class UToolMenu* Menu);
};
