// Copyright 2022 wevet works All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "GameplayTagContainer.h"
#include "Beat/BendsChoiceTypes.h"
#include "BendsChoiceSubsystem.generated.h"

/**
* 選択肢 1 つ
*/
USTRUCT(BlueprintType)
struct BENDSCORE_API FBendsChoiceOption
{
	GENERATED_BODY()

	// 呼び出し元が結果を見分けるための ID（選択肢の表の行名、会話の選択肢の番号など）
	UPROPERTY(BlueprintReadOnly, Category = "Choice")
	FName Id;

	UPROPERTY(BlueprintReadOnly, Category = "Choice")
	FText Text;

	// 出す位置。Timeout は画面に出さない（時間切れのときに選ばれる）
	UPROPERTY(BlueprintReadOnly, Category = "Choice")
	EBendsChoiceSlot Slot = EBendsChoiceSlot::Up;
};

/**
* 選択肢を出す依頼
*/
USTRUCT(BlueprintType)
struct BENDSCORE_API FBendsChoiceRequest
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Choice")
	TArray<FBendsChoiceOption> Options;

	// 位置を数で自動に決める（1 択：下、2 択：上下、3 択：上左右、4 択：十字）。会話アセットの選択肢など
	UPROPERTY(BlueprintReadOnly, Category = "Choice")
	bool bAutoLayout = false;

	// 制限時間（秒）。0 なら無制限
	UPROPERTY(BlueprintReadOnly, Category = "Choice")
	float TimeLimit = 0.f;

	// 確定に必要な長押しの時間。0 以下ならウィジェットの既定値
	UPROPERTY(BlueprintReadOnly, Category = "Choice")
	float HoldTime = 0.f;

	// 画面の種類（Bends.Choice.Style.Main / Sub など）。空なら今のエピソードから決める
	UPROPERTY(BlueprintReadOnly, Category = "Choice", meta = (Categories = "Bends.Choice.Style"))
	FGameplayTag Style;
};

/**
* 選択肢の結果
*/
USTRUCT(BlueprintType)
struct BENDSCORE_API FBendsChoiceResult
{
	GENERATED_BODY()

	// 選ばれた選択肢の ID。時間切れなら Timeout の選択肢の ID（なければ None）
	UPROPERTY(BlueprintReadOnly, Category = "Choice")
	FName Id;

	UPROPERTY(BlueprintReadOnly, Category = "Choice")
	bool bTimeout = false;

	// 取り消された（別の選択肢に置き換えられた、呼び出し元が閉じた）
	UPROPERTY(BlueprintReadOnly, Category = "Choice")
	bool bCancelled = false;
};

DECLARE_DELEGATE_OneParam(FBendsChoiceCallback, const FBendsChoiceResult& /*Result*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FBendsChoiceShownEvent, const FBendsChoiceRequest& /*Request*/);
DECLARE_MULTICAST_DELEGATE(FBendsChoiceHiddenEvent);

/**
 * 選択肢の仕組み。会話アセットからも、進行の表からも、ほかの場面からも使える。
 * 同時に出せるのは 1 つ。画面（ウィジェット）は OnChoiceShown / OnChoiceHidden を受けて出し入れし、
 * 選ばれたら SelectIndex を呼ぶ。結果は呼び出し元のコールバックに返る。
 */
UCLASS()
class BENDSCORE_API UBendsChoiceSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static UBendsChoiceSubsystem* Get(const UObject* WorldContext);

	// 選択肢を出す。今出ているものは取り消す（その呼び出し元には bCancelled で返る）。戻り値は取り消し用の番号
	int32 ShowChoices(const FBendsChoiceRequest& Request, FBendsChoiceCallback Callback);

	// 画面から呼ぶ。Index は GetActiveRequest().Options の番号
	void SelectIndex(int32 Index);
	void Select(FName Id);

	// 呼び出し元が閉じる（会話が止まった、行を出たなど）。Handle が今のものでなければ何もしない
	void CancelChoices(int32 Handle);

	bool IsActive() const { return ActiveHandle != INDEX_NONE; }
	const FBendsChoiceRequest& GetActiveRequest() const { return ActiveRequest; }
	float GetTimeRemaining() const;

	FBendsChoiceShownEvent& OnChoiceShown() { return ChoiceShown; }
	FBendsChoiceHiddenEvent& OnChoiceHidden() { return ChoiceHidden; }

	// 位置を数で決める（Timeout の選択肢は数えない）
	static void AssignAutoSlots(TArray<FBendsChoiceOption>& Options);

	// 画面の種類を決める。指定があればそれ、なければ今のエピソード（定義の ChoiceStyle → 本筋は Main、サブは Sub）
	static FGameplayTag ResolveStyle(const UObject* WorldContext, const FGameplayTag& Requested);

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
	virtual void Deinitialize() override;

private:
	void HandleTimeout();
	void Finish(const FBendsChoiceResult& Result);

	FBendsChoiceRequest ActiveRequest;
	FBendsChoiceCallback ActiveCallback;
	int32 ActiveHandle = INDEX_NONE;
	int32 NextHandle = 0;
	FTimerHandle TimeoutHandle;

	FBendsChoiceShownEvent ChoiceShown;
	FBendsChoiceHiddenEvent ChoiceHidden;
};

