// Copyright 2022 wevet works All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "BendsWeatherTypes.generated.h"

/**
 * 天気。Ultra Dynamic Weather のプリセットと同じ名前にしてある（空の BP で対応させる）
 */
UENUM(BlueprintType)
enum class EBendsWeather : uint8
{
	Keep				UMETA(DisplayName = "Keep"),	// 変えない
	Clear_Skies			UMETA(DisplayName = "Clear Skies"),
	Cloudy				UMETA(DisplayName = "Cloudy"),
	Foggy				UMETA(DisplayName = "Foggy"),
	Overcast			UMETA(DisplayName = "Overcast"),
	Partly_Cloudy		UMETA(DisplayName = "Partly Cloudy"),
	Rain				UMETA(DisplayName = "Rain"),
	Rain_Light			UMETA(DisplayName = "Rain Light"),
	Rain_Thunderstorm	UMETA(DisplayName = "Rain Thunderstorm"),
	Sand_Dust_Calm		UMETA(DisplayName = "Sand Dust Calm"),
	Sand_Dust_Storm		UMETA(DisplayName = "Sand Dust Storm"),
	Snow				UMETA(DisplayName = "Snow"),
	Snow_Blizzard		UMETA(DisplayName = "Snow Blizzard"),
	Snow_Light			UMETA(DisplayName = "Snow Light"),
};
