// Copyright 2022 wevet works All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "GameplayTagContainer.h"
#include "BendsBeatSubsystem.generated.h"

class UBendsBeatListenerComponent;

/** 世界に知らせる 1 つのアクション */
USTRUCT(BlueprintType)
struct BENDSCORE_API FBendsBeatActionContext
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Bends")
	FGameplayTag Tag;

	// = の右の値。なければ None
	UPROPERTY(BlueprintReadOnly, Category = "Bends")
	FName Param;

	// 出した行とエピソード（BeatCode）
	UPROPERTY(BlueprintReadOnly, Category = "Bends")
	FName Beat;

	UPROPERTY(BlueprintReadOnly, Category = "Bends")
	FName Episode;

	// 本筋に戻ったとき・チェックポイントから再開したときに、もう一度出した
	UPROPERTY(BlueprintReadOnly, Category = "Bends")
	bool bResumed = false;

	// あとから読み込まれたアクターへの、出し直し
	UPROPERTY(BlueprintReadOnly, Category = "Bends")
	bool bReplay = false;
};

DECLARE_MULTICAST_DELEGATE_TwoParams(FBendsBeatActionFinished, const FGameplayTag& /*Tag*/, FName /*Param*/);

/**
 * 進行の表の Actions を、世界のアクター（UBendsBeatListenerComponent）に届ける。
 * - 出したアクションはエピソードごとに覚えておき、あとから登録したコンポーネントにも届ける
 * - Sequence.Play と Video.Play は「待つアクション」。受け取った側が FinishAction で終わりを知らせる
 */
UCLASS()
class BENDSCORE_API UBendsBeatSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static UBendsBeatSubsystem* Get(const UObject* WorldContext);

	virtual void Deinitialize() override;

	// 届けて、受け取ったコンポーネントの数を返す
	int32 DispatchAction(const FBendsBeatActionContext& Context);

	// 待つアクションが終わった
	void FinishAction(const FGameplayTag& Tag, FName Param);
	FBendsBeatActionFinished& OnActionFinished() { return ActionFinished; }

	// 行が終わりを待つアクションか（Sequence.Play、Video.Play）
	static bool IsWaitableAction(const FGameplayTag& Tag);

	void RegisterListener(UBendsBeatListenerComponent* Listener);
	void UnregisterListener(UBendsBeatListenerComponent* Listener);

	// エピソードを始めるとき・終えるときに、そのエピソードで出したアクションを忘れる
	void ClearHistory(FName Episode);

private:
	TArray<TWeakObjectPtr<UBendsBeatListenerComponent>> Listeners;
	TArray<FBendsBeatActionContext> History;
	FBendsBeatActionFinished ActionFinished;
};

