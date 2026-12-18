// Copyright 2022 wevet works All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "BendsLookTypes.generated.h"

/** 目（眼球）の動かし方 */
UENUM(BlueprintType)
enum class EBendsGazeMode : uint8
{
	Free,	// 目は触らない（顔のアニメーションのまま）
	Target,	// 見る先を見る
	Wander,	// 顔の向きのまわりで泳がせる
	Avert,	// 見る先から目をそらし、そのまわりで泳がせる
};

/** Avert でそらす向き */
UENUM(BlueprintType)
enum class EBendsGazeAvertDirection : uint8
{
	Down,	// 伏し目
	Side,	// 見る先と反対の横
	Away,	// 見る先と反対の、横と下の間
};

/** 頭（プレイヤーはカメラ）の向け方 */
USTRUCT(BlueprintType)
struct BENDSCORE_API FBendsLookHeadSettings
{
	GENERATED_BODY()

	// 向ける速さ
	UPROPERTY(EditAnywhere, Category = "Head", meta = (ClampMin = 0.1))
	float InterpSpeed = 4.f;

	// プレイヤー：向けているあいだ、視点の操作を止める
	UPROPERTY(EditAnywhere, Category = "Head")
	bool bBlockPlayerLook = false;

	// プレイヤー：動かした角度の合計がこれを超えたら離す（止めていると 1 秒でこの角度ぶん戻る）。0 なら振りほどけない
	UPROPERTY(EditAnywhere, Category = "Head", meta = (ClampMin = 0.0))
	float BreakAngle = 0.f;

	// この角度より近づいたら「向いた」とみなす。時間はここから数える
	UPROPERTY(EditAnywhere, Category = "Head", meta = (ClampMin = 0.1))
	float AcquireAngle = 3.f;
};

/** 目（眼球）の動かし方。角度は頭に対するヨー（X）とピッチ（Y） */
USTRUCT(BlueprintType)
struct BENDSCORE_API FBendsLookGazeSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Gaze")
	EBendsGazeMode Mode = EBendsGazeMode::Target;

	// 泳ぐ範囲（中心からの角度）
	UPROPERTY(EditAnywhere, Category = "Gaze", meta = (EditCondition = "Mode == EBendsGazeMode::Wander || Mode == EBendsGazeMode::Avert"))
	FVector2D WanderRange = FVector2D(12.f, 6.f);

	// 1 か所に止まる時間（秒）
	UPROPERTY(EditAnywhere, Category = "Gaze", meta = (EditCondition = "Mode == EBendsGazeMode::Wander || Mode == EBendsGazeMode::Avert"))
	FFloatInterval FixationTime = FFloatInterval(0.3f, 1.2f);

	// そらす向きと角度
	UPROPERTY(EditAnywhere, Category = "Gaze", meta = (EditCondition = "Mode == EBendsGazeMode::Avert"))
	EBendsGazeAvertDirection AvertDirection = EBendsGazeAvertDirection::Away;

	UPROPERTY(EditAnywhere, Category = "Gaze", meta = (ClampMin = 0.0, EditCondition = "Mode == EBendsGazeMode::Avert"))
	float AvertAngle = 20.f;

	// 視線が動く速さ（度/秒）。サッカードは 300〜500 くらい
	UPROPERTY(EditAnywhere, Category = "Gaze", meta = (ClampMin = 1.0))
	float SaccadeSpeed = 400.f;

	// 止まっているあいだの小さな揺れ（度）
	UPROPERTY(EditAnywhere, Category = "Gaze", meta = (ClampMin = 0.0))
	float Jitter = 0.3f;

	// 目が向ける限界（頭に対する角度）
	UPROPERTY(EditAnywhere, Category = "Gaze")
	FVector2D Limit = FVector2D(35.f, 25.f);

	// 顔のアニメーションの上に重ねる強さへ移る速さ
	UPROPERTY(EditAnywhere, Category = "Gaze", meta = (ClampMin = 0.1))
	float BlendSpeed = 6.f;
};

/** 視線の誘導のプリセット。頭と目の片方だけでもよい */
USTRUCT(BlueprintType)
struct BENDSCORE_API FBendsLookPreset
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Look")
	bool bUseHead = true;

	UPROPERTY(EditAnywhere, Category = "Look", meta = (EditCondition = "bUseHead"))
	FBendsLookHeadSettings Head;

	UPROPERTY(EditAnywhere, Category = "Look")
	bool bUseGaze = true;

	UPROPERTY(EditAnywhere, Category = "Look", meta = (EditCondition = "bUseGaze"))
	FBendsLookGazeSettings Gaze;

	// 時間を指定しなかったときの長さ（秒）。0 なら離すまで
	UPROPERTY(EditAnywhere, Category = "Look", meta = (ClampMin = 0.0))
	float DefaultDuration = 0.f;

	// 見る先が要るか（頭を使う、または目が Target / Avert）
	bool NeedsTarget() const;
};

/** 見る側の部品が持つ、1 つの依頼 */
struct FBendsLookRequest
{
	int32 Handle = 0;
	FName PresetName;
	FBendsLookPreset Preset;
	TWeakObjectPtr<AActor> Target;

	// 離すまでの秒数（頭を使う依頼は向いてから数える）。0 なら離すまで
	float Duration = 0.f;

	// まとめて離すための名前（台詞の ID など）
	FName Source;

	float HeldTime = 0.f;
	bool bAcquired = false;
};

