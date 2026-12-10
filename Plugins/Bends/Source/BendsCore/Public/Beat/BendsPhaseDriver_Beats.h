// Copyright 2022 wevet works All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Episode/Driver/BendsPhaseDriver.h"
#include "BendsPhaseDriver_Beats.generated.h"

class UBendsBeatEpisodeRule;

/**
 * 進行の表のセクション 1 つを実行するドライバー。
 * （段階 3 で実装する。今は行を並べて、すぐ次のセクションへ進む）
 */
UCLASS()
class BENDSCORE_API UBendsPhaseDriver_Beats : public UBendsPhaseDriver
{
	GENERATED_BODY()

public:
	virtual FName GetCurrentBeat() const override { return CurrentBeat; }

protected:
	virtual void OnBegin() override;

	UBendsBeatEpisodeRule* GetBeatRule() const;

	FName CurrentBeat;
};


