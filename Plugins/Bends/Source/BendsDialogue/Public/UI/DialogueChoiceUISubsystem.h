// Copyright 2022 wevet works All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "GameplayTagContainer.h"
#include "DialogueChoiceUISubsystem.generated.h"

class UDialogueChoiceWidget;
struct FBendsChoiceRequest;

/**
 * 選択肢の画面を出し入れする。UBendsChoiceSubsystem の通知を受け、画面の種類（Style）ごとにウィジェットを選ぶ。
 * ウィジェットの決め方：
 *   1. その種類で登録されたもの（RegisterWidget）
 *   2. 設定の ChoiceWidgetClasses から作る
 *   3. 既定（種類を空で登録されたもの → 設定の DefaultChoiceWidgetClass から作る）
 */
UCLASS()
class BENDSDIALOGUE_API UDialogueChoiceUISubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static UDialogueChoiceUISubsystem* Get(const UObject* WorldContext);

	// ゲーム側で作ったウィジェットを使うとき。Style が空なら既定として登録する
	void RegisterWidget(const FGameplayTag& Style, UDialogueChoiceWidget* Widget);
	void UnregisterWidget(UDialogueChoiceWidget* Widget);

	// 今選択肢を出しているウィジェット（入力を渡すため）
	UDialogueChoiceWidget* GetActiveWidget() const { return ActiveWidget; }

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void HandleShown(const FBendsChoiceRequest& Request);
	void HandleHidden();

	UFUNCTION()
	void HandleWidgetSelected(int32 ChoiceIndex);

	UDialogueChoiceWidget* ResolveWidget(const FGameplayTag& Style);
	UDialogueChoiceWidget* CreateFromClass(const FGameplayTag& Key, const TSoftClassPtr<UDialogueChoiceWidget>& Class);

	// 登録されたもの、作ったもの。キーは画面の種類（空は既定）
	UPROPERTY(Transient)
	TMap<FGameplayTag, TObjectPtr<UDialogueChoiceWidget>> Widgets;

	UPROPERTY(Transient)
	TObjectPtr<UDialogueChoiceWidget> ActiveWidget;
};

