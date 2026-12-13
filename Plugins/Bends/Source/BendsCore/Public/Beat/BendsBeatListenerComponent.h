// Copyright 2022 wevet works All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "Beat/BendsBeatSubsystem.h"
#include "BendsBeatListenerComponent.generated.h"

DECLARE_MULTICAST_DELEGATE_OneParam(FBendsBeatActionNative, const FBendsBeatActionContext& /*Context*/);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FBendsBeatActionEvent, const FBendsBeatActionContext&, Context);

/**
 * 進行の表の Actions を受け取る。アクターに付ける。
 * - Actions：受け取るタグ（親のタグでもよい）
 * - ListenerId：= の右の値がこれと同じものだけ受け取る。None なら値を問わない
 * - C++ は HandleAction を上書きするか、OnBeatActionNative に登録する。Blueprint は OnBeatAction
 * - 待つアクション（Sequence.Play、Video.Play）を受け取ったら、終わったときに FinishAction を呼ぶ
 * - 同じアクションが 2 回届くことがある（本筋に戻ったとき・再開のとき）。2 回目でも困らないように作る
 */
UCLASS(ClassGroup = (Bends), meta = (BlueprintSpawnableComponent))
class BENDSCORE_API UBendsBeatListenerComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UBendsBeatListenerComponent();

	virtual bool Accepts(const FBendsBeatActionContext& Context) const;
	void ReceiveAction(const FBendsBeatActionContext& Context);

	bool ShouldReceiveReplay() const { return bReceiveReplay; }
	FBendsBeatActionNative& OnBeatActionNative() { return NativeAction; }

	// 待つアクションの終わりを知らせる（Blueprint の動画などから）
	UFUNCTION(BlueprintCallable, Category = "Bends|Beat")
	void FinishAction(FGameplayTag Tag, FName Param);

	UPROPERTY(BlueprintAssignable, Category = "Bends|Beat")
	FBendsBeatActionEvent OnBeatAction;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	virtual void HandleAction(const FBendsBeatActionContext& Context) {}

	UPROPERTY(EditAnywhere, Category = "Bends|Beat")
	FName ListenerId;

	UPROPERTY(EditAnywhere, Category = "Bends|Beat")
	FGameplayTagContainer Actions;

	// あとから読み込まれたとき、このエピソードで出たアクションを受け取る
	UPROPERTY(EditAnywhere, Category = "Bends|Beat")
	bool bReceiveReplay = true;

private:
	FBendsBeatActionNative NativeAction;
};

