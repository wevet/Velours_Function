// Copyright 2022 wevet works All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Look/BendsLookTypes.h"
#include "BendsLookPresetLibrary.generated.h"

/**
 * 視線の誘導のプリセットを名前で並べる。プロジェクト設定（Bends > Core > Look）で指定する。
 * Hard、Soft、Wander、Avert は最初から入っている。同じ名前を入れると上書きできる。
 */
UCLASS(BlueprintType)
class BENDSCORE_API UBendsLookPresetLibrary : public UDataAsset
{
	GENERATED_BODY()

public:
	const TMap<FName, FBendsLookPreset>& GetPresets() const { return Presets; }

protected:
	UPROPERTY(EditAnywhere, Category = "Look", meta = (ForceInlineRow))
	TMap<FName, FBendsLookPreset> Presets;
};
