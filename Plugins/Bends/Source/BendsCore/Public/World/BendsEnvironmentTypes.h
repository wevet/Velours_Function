// Copyright 2022 wevet works All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "World/BendsWeatherTypes.h"
#include "BendsEnvironmentTypes.generated.h"

/**
 * 環境の表の 1 行（Environment.csv）。行名 = 進行の表の行名。その行に入ったときに反映する。
 * 空のセルは「前のまま」。数値の列は空を表すために FString で持つ（ParseRow で数値にする）。
 * 列を足すときは、FString の UPROPERTY を足すだけでよい（Weather、WeatherTransitionTime、Note 以外は数値の列として読む）。
 */
USTRUCT(BlueprintType)
struct BENDSCORE_API FBendsEnvironmentRow : public FTableRowBase
{
	GENERATED_BODY()

	// 天気（EBendsWeather の名前。Rain_Thunderstorm など）。空なら前のまま
	UPROPERTY(EditAnywhere, Category = "Environment")
	FName Weather;

	// 天気・値を移す時間（秒）。空なら 0
	UPROPERTY(EditAnywhere, Category = "Environment")
	FString WeatherTransitionTime;

	// ここから下は数値の列。空なら前のまま。値は UDW の天気のプリセット（UDS_Weather_Settings）の単位のまま
	// 0〜10
	UPROPERTY(EditAnywhere, Category = "Environment|Values")
	FString CloudCoverage;

	UPROPERTY(EditAnywhere, Category = "Environment|Values")
	FString Rain;

	UPROPERTY(EditAnywhere, Category = "Environment|Values")
	FString Snow;

	// Thunder/Lightning
	UPROPERTY(EditAnywhere, Category = "Environment|Values")
	FString Thunder;

	// Wind Intensity
	UPROPERTY(EditAnywhere, Category = "Environment|Values")
	FString Wind;

	UPROPERTY(EditAnywhere, Category = "Environment|Values")
	FString Fog;

	UPROPERTY(EditAnywhere, Category = "Environment|Values")
	FString Dust;

	// 0〜1（Material Wetness / Snow Coverage / Dust Coverage）
	UPROPERTY(EditAnywhere, Category = "Environment|Values")
	FString Wetness;

	UPROPERTY(EditAnywhere, Category = "Environment|Values")
	FString SnowCoverage;

	UPROPERTY(EditAnywhere, Category = "Environment|Values")
	FString DustCoverage;

	UPROPERTY(EditAnywhere, Category = "Environment")
	FString Note;
};

/** 1 行を読んだ結果（書いてあるものだけ） */
struct BENDSCORE_API FBendsEnvironmentChange
{
	// Keep なら変えない
	EBendsWeather Weather = EBendsWeather::Keep;
	float TransitionTime = 0.f;
	// 書いてある数値の列だけ（Rain、Wind …）
	TMap<FName, float> Values;

	bool IsEmpty() const { return Weather == EBendsWeather::Keep && Values.IsEmpty(); }
};


/**
 * 今の環境。UBendsEnvironmentSubsystem が持ち、保存にも入る（チェックポイントの時点のもの）。
 * Values はプリセットへの上書き。ない列はプリセットのまま。
 */
USTRUCT(BlueprintType)
struct BENDSCORE_API FBendsEnvironmentState
{
	GENERATED_BODY()

	// Keep：まだ決まっていない（空はレベルに置いた設定のまま）
	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Environment")
	EBendsWeather Weather = EBendsWeather::Keep;

	// 書いたことのある数値の列（Rain、Wind …）。値は UDW の単位のまま
	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Environment")
	TMap<FName, float> Values;

	// 1 行の変化を重ねる。天気が変わったら、それまでの上書きは消す（新しいプリセットの値に戻る）
	void Apply(const FBendsEnvironmentChange& Change);

	bool IsSet() const { return Weather != EBendsWeather::Keep || !Values.IsEmpty(); }
	bool Equals(const FBendsEnvironmentState& Other) const;
	FString ToString() const;
};


namespace BendsEnvironment
{
	// 天気の名前を読む（Rain、Rain_Thunderstorm …）。読めなければ false
	BENDSCORE_API bool ParseWeather(FName Name, EBendsWeather& OutWeather);

	// 1 行を読む。読めない値は OutErrors に足して、その値だけとばす。エラーがなければ true
	BENDSCORE_API bool ParseRow(const FBendsEnvironmentRow& Row, FBendsEnvironmentChange& OutChange, TArray<FString>& OutErrors);
}

