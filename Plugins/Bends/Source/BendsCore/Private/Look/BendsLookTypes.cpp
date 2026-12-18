// Copyright 2022 wevet works All Rights Reserved.

#include "Look/BendsLookTypes.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(BendsLookTypes)

bool FBendsLookPreset::NeedsTarget() const
{
	if (bUseHead)
	{
		return true;
	}
	return bUseGaze && (Gaze.Mode == EBendsGazeMode::Target || Gaze.Mode == EBendsGazeMode::Avert);
}
