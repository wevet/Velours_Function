// Copyright 2022 wevet works All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "BendsWorldTimeSubsystem.generated.h"

class UBendsOperationClock;

DECLARE_MULTICAST_DELEGATE_OneParam(FBendsWorldTimeChanged, float /*Hours（0〜24）*/);

/**
 * 世界の時刻（空の明るさ、昼と夜）。ゲームを通して 1 本で続き、保存に入る。
 * - 進み方：今のエピソードの定義の Environment.WorldTimeScale（負なら設定の WorldTimeScale、0 なら止める）
 * - Environment.bFollowOperationClock のエピソードでは、作戦の時計が動いている間、作戦の時計に合わせる
 * - SkipTo：見える速さで時刻を進める（エピソードを始めたい時間帯まで）
 * - 空は OnWorldTimeChanged を受けて合わせる（Velours の ASkyActor）
 */
UCLASS()
class BENDSCORE_API UBendsWorldTimeSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static UBendsWorldTimeSubsystem* Get(const UObject* WorldContext);

	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	double GetSeconds() const { return Seconds; }
	float GetHours() const { return static_cast<float>(Seconds / 3600.0); }
	void SetHours(float Hours);

	// 時間帯の中か（From > To なら日付をまたぐ。同じなら常に外）
	bool IsInWindow(float FromHours, float ToHours) const;

	// Hours まで、Duration 秒かけて進める（戻さない。次にその時刻が来るところまで）。Duration が 0 ならすぐ
	void SkipTo(float Hours, float Duration, FSimpleDelegate OnFinished);
	bool IsSkipping() const { return bSkipping; }

	FBendsWorldTimeChanged& OnWorldTimeChanged() { return WorldTimeChanged; }

	float GetScale() const;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	const UBendsOperationClock* GetFollowedClock() const;
	void SetSecondsInternal(double NewSeconds);
	void FinishSkip();

	double Seconds = 0.0;

	bool bSkipping = false;
	double SkipFrom = 0.0;
	double SkipDelta = 0.0;
	float SkipDuration = 0.f;
	float SkipElapsed = 0.f;
	FSimpleDelegate SkipFinished;

	FBendsWorldTimeChanged WorldTimeChanged;
};

