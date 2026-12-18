// Copyright 2022 wevet works All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Look/BendsLookTypes.h"
#include "BendsLookSubsystem.generated.h"

class UBendsLookAtComponent;
class UBendsLookAtPointComponent;

/**
 * 視線の誘導の窓口。見る側（UBendsLookAtComponent を持つアクター）に、プリセットと見る先で依頼する。
 * 非戦闘時の演出用。戦闘時のロックオン（HitTarget）は LocomotionComponent 側が優先する。
 */
UCLASS()
class BENDSCORE_API UBendsLookSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static UBendsLookSubsystem* Get(const UObject* WorldContext);

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	// 見る。Duration：負ならプリセットの既定、0 なら離すまで。ハンドルを返す（0 は失敗）
	int32 Look(AActor* Looker, FName PresetName, AActor* Target = nullptr, float Duration = -1.f, FName Source = NAME_None);
	void Release(int32 Handle);
	void ReleaseLooker(AActor* Looker);
	void ReleaseSource(AActor* Looker, FName Source);

	const FBendsLookPreset* FindPreset(FName PresetName) const { return Presets.Find(PresetName); }

	// 見る点：IBendsLookAtTarget → UBendsLookAtPointComponent → ポーンの目の位置 → ActorLocation
	static bool ResolveLookAtPoint(AActor* Target, FVector& OutPoint);
	static UBendsLookAtComponent* FindLookComponent(AActor* Looker);

	// 名前で探せる見る点（マスターから呼ぶとき用）
	void RegisterPoint(UBendsLookAtPointComponent* Point);
	void UnregisterPoint(UBendsLookAtPointComponent* Point);
	AActor* FindPointActor(FName PointName) const;

	// UBendsLookAtComponent が依頼を外したとき
	void ForgetHandle(int32 Handle) { Handles.Remove(Handle); }

	// Blueprint・Sequencer
	UFUNCTION(BlueprintCallable, Category = "Bends|Look", meta = (DisplayName = "Look"))
	int32 K2_Look(AActor* Looker, FName PresetName, AActor* Target, float Duration = -1.f);

	UFUNCTION(BlueprintCallable, Category = "Bends|Look", meta = (DisplayName = "Release Look"))
	void K2_Release(int32 Handle);

	UFUNCTION(BlueprintCallable, Category = "Bends|Look", meta = (DisplayName = "Release Looker"))
	void K2_ReleaseLooker(AActor* Looker);

private:
	void LoadPresets();

	TMap<FName, FBendsLookPreset> Presets;
	TMap<int32, TWeakObjectPtr<UBendsLookAtComponent>> Handles;
	TMap<FName, TWeakObjectPtr<UBendsLookAtPointComponent>> Points;
	int32 NextHandle = 1;
};

