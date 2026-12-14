// Copyright 2022 wevet works All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "BendsImportEpisodesCommandlet.generated.h"

/**
 * エピソードの CSV をまとめて取り込む。
 * -run=BendsImportEpisodes [-Part=Pt1] [-Episode=PR]
 * 省略したものは全部。エラーがあれば 1 を返す
 */
UCLASS()
class BENDSEDITOR_API UBendsImportEpisodesCommandlet : public UCommandlet
{
	GENERATED_BODY()

public:
	UBendsImportEpisodesCommandlet();
	virtual int32 Main(const FString& Params) override;
};

