// Copyright 2022 wevet works All Rights Reserved.

#include "World/BendsEnvironmentTypes.h"
#include "UObject/UnrealType.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(BendsEnvironmentTypes)

namespace BendsEnvironment
{
	bool ParseWeather(FName Name, EBendsWeather& OutWeather)
	{
		const UEnum* Enum = StaticEnum<EBendsWeather>();
		if (!Enum)
		{
			return false;
		}

		int64 Value = Enum->GetValueByNameString(Name.ToString());
		if (Value == INDEX_NONE)
		{
			Value = Enum->GetValueByNameString(Enum->GenerateFullEnumName(*Name.ToString()));
		}
		if (Value == INDEX_NONE)
		{
			return false;
		}
		OutWeather = static_cast<EBendsWeather>(Value);
		return true;
	}

	static bool ParseNumber(const FString& Source, float& OutValue)
	{
		const FString Trimmed = Source.TrimStartAndEnd();
		if (Trimmed.IsEmpty() || !Trimmed.IsNumeric())
		{
			return false;
		}
		OutValue = FCString::Atof(*Trimmed);
		return true;
	}

	bool ParseRow(const FBendsEnvironmentRow& Row, FBendsEnvironmentChange& OutChange, TArray<FString>& OutErrors)
	{
		const int32 ErrorsBefore = OutErrors.Num();
		OutChange = FBendsEnvironmentChange();

		// 天気
		if (!Row.Weather.IsNone())
		{
			if (!ParseWeather(Row.Weather, OutChange.Weather))
			{
				OutErrors.Add(FString::Printf(TEXT("Weather '%s' is not a weather name."), *Row.Weather.ToString()));
			}
		}

		// 移す時間
		if (!Row.WeatherTransitionTime.TrimStartAndEnd().IsEmpty())
		{
			if (!ParseNumber(Row.WeatherTransitionTime, OutChange.TransitionTime) || OutChange.TransitionTime < 0.f)
			{
				OutErrors.Add(FString::Printf(TEXT("WeatherTransitionTime '%s' is not a number >= 0."), *Row.WeatherTransitionTime));
				OutChange.TransitionTime = 0.f;
			}
		}

		// 数値の列（Weather、WeatherTransitionTime、Note 以外の FString の列すべて）
		static const FName WeatherTimeName = GET_MEMBER_NAME_CHECKED(FBendsEnvironmentRow, WeatherTransitionTime);
		static const FName NoteName = GET_MEMBER_NAME_CHECKED(FBendsEnvironmentRow, Note);

		for (TFieldIterator<FStrProperty> It(FBendsEnvironmentRow::StaticStruct()); It; ++It)
		{
			const FStrProperty* Property = *It;
			const FName Column = Property->GetFName();
			if (Column == WeatherTimeName || Column == NoteName)
			{
				continue;
			}

			const FString& Source = *Property->ContainerPtrToValuePtr<FString>(&Row);
			if (Source.TrimStartAndEnd().IsEmpty())
			{
				continue; // 前のまま
			}

			float Value = 0.f;
			if (ParseNumber(Source, Value))
			{
				OutChange.Values.Add(Column, Value);
			}
			else
			{
				OutErrors.Add(FString::Printf(TEXT("%s '%s' is not a number."), *Column.ToString(), *Source));
			}
		}

		return OutErrors.Num() == ErrorsBefore;
	}
}


void FBendsEnvironmentState::Apply(const FBendsEnvironmentChange& Change)
{
	if (Change.Weather != EBendsWeather::Keep && Change.Weather != Weather)
	{
		Weather = Change.Weather;
		Values.Reset();
	}

	for (const TPair<FName, float>& Pair : Change.Values)
	{
		Values.Add(Pair.Key, Pair.Value);
	}
}

bool FBendsEnvironmentState::Equals(const FBendsEnvironmentState& Other) const
{
	return Weather == Other.Weather && Values.OrderIndependentCompareEqual(Other.Values);
}

FString FBendsEnvironmentState::ToString() const
{
	FString Result = UEnum::GetValueAsString(Weather);
	for (const TPair<FName, float>& Pair : Values)
	{
		Result += FString::Printf(TEXT(" %s=%.2f"), *Pair.Key.ToString(), Pair.Value);
	}
	return Result;
}

