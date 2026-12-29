// Copyright 2022 wevet works All Rights Reserved.

#pragma once

#include "Modules/ModuleManager.h"
#include "Logging/LogMacros.h"

BENDSROAD_API DECLARE_LOG_CATEGORY_EXTERN(LogBendsRoad, Log, All);

class FBendsRoadModule : public IModuleInterface
{
public:

	/** IModuleInterface implementation */
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;
};
