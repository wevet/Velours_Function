// Copyright 2022 wevet works All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "GameplayTagContainer.h"
#include "Interaction/BendsInteractionTypes.h"
#include "BendsInteractionEffect.generated.h"

class UBendsEpisodeRule;
class UBendsEpisodeDefinition;

/**
 * The base class for result components in Interact.
 * Configure multiple settings in combination in the details panel for the Interact target.
 * Execution occurs either the moment the hand touches the object (a "Contact" event) or immediately if there is no animation.
 * If you need a new result, inherit from this class and implement the `Execute` method.
 */
UCLASS(Abstract, EditInlineNew, DefaultToInstanced, CollapseCategories)
class BENDSINTERACTION_API UBendsInteractionEffect : public UObject
{
	GENERATED_BODY()

public:
	virtual void Execute(const FBendsInteractionContext& Context) {}

protected:
	static UBendsEpisodeRule* GetRule(const FBendsInteractionContext& Context);
};


/** ルールに目標を通知する（UBendsPhaseDriver_Objectivesで受ける） */
UCLASS(meta = (DisplayName = "Objective"))
class BENDSINTERACTION_API UBendsInteractionEffect_Objective : public UBendsInteractionEffect
{
	GENERATED_BODY()

public:
	virtual void Execute(const FBendsInteractionContext& Context) override;

	UPROPERTY(EditAnywhere, Category = "Effect", meta = (Categories = "Bends.Objective"))
	FGameplayTag Objective;
};

/** フラグを足す */
UCLASS(meta = (DisplayName = "Flag"))
class BENDSINTERACTION_API UBendsInteractionEffect_Flag : public UBendsInteractionEffect
{
	GENERATED_BODY()

public:
	virtual void Execute(const FBendsInteractionContext& Context) override;

	UPROPERTY(EditAnywhere, Category = "Effect", meta = (Categories = "Bends.Flag"))
	FGameplayTag Flag;

	UPROPERTY(EditAnywhere, Category = "Effect")
	int32 Delta = 1;
};

/** ルールに汎用のトリガーを送る（EPのルールのOnTriggerで受ける） */
UCLASS(meta = (DisplayName = "Trigger"))
class BENDSINTERACTION_API UBendsInteractionEffect_Trigger : public UBendsInteractionEffect
{
	GENERATED_BODY()

public:
	virtual void Execute(const FBendsInteractionContext& Context) override;

	UPROPERTY(EditAnywhere, Category = "Effect", meta = (Categories = "Bends.Trigger"))
	FGameplayTag Trigger;

	// 対象の名前（Complete の Pickup:Pills の Pills）空なら名前なし
	UPROPERTY(EditAnywhere, Category = "Effect")
	FName TargetName;
};

/** 作戦の時計のホールドを解く */
UCLASS(meta = (DisplayName = "Resolve Hold"))
class BENDSINTERACTION_API UBendsInteractionEffect_ResolveHold : public UBendsInteractionEffect
{
	GENERATED_BODY()

public:
	virtual void Execute(const FBendsInteractionContext& Context) override;

	UPROPERTY(EditAnywhere, Category = "Effect", meta = (Categories = "Bends.Clock"))
	FGameplayTag HoldTag;
};

/** サブを始める（途中なら続きから）。人でも物でも、発生元に付ける */
UCLASS(meta = (DisplayName = "Start Sub Episode"))
class BENDSINTERACTION_API UBendsInteractionEffect_StartSubEpisode : public UBendsInteractionEffect
{
	GENERATED_BODY()

public:
	virtual void Execute(const FBendsInteractionContext& Context) override;

	UPROPERTY(EditAnywhere, Category = "Effect")
	TSoftObjectPtr<UBendsEpisodeDefinition> Episode;
};

/** 調べた人（Instigator）に、調べた物を見させる */
UCLASS(meta = (DisplayName = "Look"))
class BENDSINTERACTION_API UBendsInteractionEffect_Look : public UBendsInteractionEffect
{
	GENERATED_BODY()

public:
	virtual void Execute(const FBendsInteractionContext& Context) override;

	// プリセット名（Hard、Soft など）
	UPROPERTY(EditAnywhere, Category = "Effect")
	FName Preset = TEXT("Hard");

	// 向いてから離すまでの秒数（インタラクトは行の終わりがないので、必ず入れる）
	UPROPERTY(EditAnywhere, Category = "Effect", meta = (ClampMin = 0.1))
	float Duration = 1.5f;
};

