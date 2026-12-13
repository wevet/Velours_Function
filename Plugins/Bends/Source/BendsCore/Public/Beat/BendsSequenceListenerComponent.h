// Copyright 2022 wevet works All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Beat/BendsBeatListenerComponent.h"
#include "BendsSequenceListenerComponent.generated.h"

class ULevelSequencePlayer;

/**
 * Level Sequence Actor に付ける。Sequence.Play=ListenerId で最初から再生し、終わったら行に知らせる（SequenceEnd）。
 * - ListenerId は必ず入れる（CS_E1_010 など）
 * - Level Sequence Actor の Auto Play は切っておく
 * - 出し直し（bReplay）では再生しない
 */
UCLASS(ClassGroup = (Bends), meta = (BlueprintSpawnableComponent))
class BENDSCORE_API UBendsSequenceListenerComponent : public UBendsBeatListenerComponent
{
	GENERATED_BODY()

public:
	UBendsSequenceListenerComponent();

	virtual bool Accepts(const FBendsBeatActionContext& Context) const override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void HandleAction(const FBendsBeatActionContext& Context) override;

private:
	ULevelSequencePlayer* GetPlayer() const;
	UFUNCTION()
	void HandleSequenceFinished();

	void FinishPlaying();

	FGameplayTag PlayingTag;
	FName PlayingParam;
	bool bPlaying = false;
	bool bBound = false;
};
