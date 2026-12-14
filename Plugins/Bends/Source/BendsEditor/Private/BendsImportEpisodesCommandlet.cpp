// Copyright 2022 wevet works All Rights Reserved.

#include "BendsImportEpisodesCommandlet.h"
#include "BendsEpisodeImporter.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(BendsImportEpisodesCommandlet)

UBendsImportEpisodesCommandlet::UBendsImportEpisodesCommandlet()
{
	IsClient = false;
	IsEditor = true;
	IsServer = false;
	LogToConsole = true;
}

int32 UBendsImportEpisodesCommandlet::Main(const FString& Params)
{
	FString Part;
	FString Episode;
	FParse::Value(*Params, TEXT("Part="), Part);
	FParse::Value(*Params, TEXT("Episode="), Episode);

	FBendsImportResult Result;
	if (Part.IsEmpty())
	{
		Result = FBendsEpisodeImporter::ImportAll();
	}
	else if (Episode.IsEmpty())
	{
		Result = FBendsEpisodeImporter::ImportPart(Part);
	}
	else
	{
		Result = FBendsEpisodeImporter::ImportEpisodes(Part, { FName(*Episode) });
	}

	return Result.Errors > 0 ? 1 : 0;
}

