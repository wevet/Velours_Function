// Copyright 2022 wevet works All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Look/BendsLookTypes.h"
#include "BendsLookAtComponent.generated.h"

class APlayerController;

/**
 * 見る側の部品。見る側のアクター（プレイヤーのポーン、NPC）に付ける。
 * - 依頼は UBendsLookSubsystem::Look から来る。頭と目は、それぞれ「その部分を指定している一番新しい依頼」が効く
 * - 頭：プレイヤーなら ControlRotation（FPS・TPS のカメラ）。NPC は派生クラスで当てる（ApplyHead、ClearHead）
 * - 目：GazeYaw / GazePitch / GazeAlpha（頭に対する角度）を出す。顔の AnimBP が読んで、目のカーブに変える
 */
UCLASS(ClassGroup = (Bends), meta = (BlueprintSpawnableComponent))
class BENDSCORE_API UBendsLookAtComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UBendsLookAtComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	// UBendsLookSubsystem から呼ぶ
	void AddRequest(int32 Handle, FName PresetName, const FBendsLookPreset& Preset, AActor* Target, float Duration, FName Source);
	bool RemoveRequest(int32 Handle);
	void RemoveBySource(FName Source);
	void RemoveAll();

	float GetGazeYaw() const { return GazeYaw; }
	float GetGazePitch() const { return GazePitch; }
	float GetGazeAlpha() const { return GazeAlpha; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	// 見る側の目の位置（ワールド）
	virtual FVector GetEyeLocation() const;

	// 頭の向き（ワールド）。目の角度はこれに対して出す
	virtual FRotator GetHeadRotation() const;

	// 頭を向ける。向いたら true。既定はプレイヤーの ControlRotation
	virtual bool ApplyHead(const FVector& TargetPoint, const FBendsLookHeadSettings& Settings, float DeltaTime);

	// 頭の依頼がなくなった
	virtual void ClearHead() {}

	// 頭の依頼が変わった（Hard の視点の操作を止める・戻す）
	virtual void OnHeadRequestChanged(const FBendsLookHeadSettings* NewSettings);

	// プレイヤーが振りほどいたか
	virtual bool IsHeadBroken(const FBendsLookHeadSettings& Settings, float DeltaTime);

	APlayerController* GetLocalPlayerController() const;
	static float AngleBetween(const FRotator& A, const FRotator& B);

	// プレイヤーに向けるピッチの範囲（真上・真下を向かせない）
	UPROPERTY(EditAnywhere, Category = "Bends|Look")
	FFloatInterval PlayerPitchRange = FFloatInterval(-70.f, 70.f);

	// 目の向き（頭に対する角度）と、顔のアニメーションに重ねる強さ
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Bends|Look")
	float GazeYaw = 0.f;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Bends|Look")
	float GazePitch = 0.f;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Bends|Look")
	float GazeAlpha = 0.f;

private:
	FBendsLookRequest* FindNewest(bool bHead);
	bool ResolveTargetPoint(const FBendsLookRequest& Request, FVector& OutPoint) const;
	void UpdateGaze(FBendsLookRequest* Request, float DeltaTime, TArray<int32>& OutFinished);
	FVector2D ToHeadAngles(const FVector& Point) const;
	FVector2D MakeAvertCenter(const FBendsLookGazeSettings& Settings, const FVector2D& TargetAngles) const;
	void ResetHeadState();

	TArray<FBendsLookRequest> Requests; // 後ろほど新しい
	int32 HeadHandle = 0;
	int32 GazeHandle = 0;

	// プレイヤー
	TWeakObjectPtr<APlayerController> BlockedController;
	FRotator LastApplied = FRotator::ZeroRotator;
	float BreakAccum = 0.f;
	bool bHasLastApplied = false;
	bool bLookBlocked = false;

	// 目
	FRandomStream Random;
	FVector2D GazeCurrent = FVector2D::ZeroVector;
	FVector2D SaccadeOffset = FVector2D::ZeroVector;
	FVector2D JitterOffset = FVector2D::ZeroVector;
	float FixationTimer = 0.f;
	float JitterTimer = 0.f;
	float CurrentBlendSpeed = 6.f;
};

