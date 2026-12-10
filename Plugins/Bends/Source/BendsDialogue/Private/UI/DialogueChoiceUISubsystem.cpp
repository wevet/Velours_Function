// Copyright 2022 wevet works All Rights Reserved.

#include "UI/DialogueChoiceUISubsystem.h"
#include "UI/DialogueChoiceWidget.h"
#include "Dialogue/BendsDialogueSettings.h"
#include "Choice/BendsChoiceSubsystem.h"
#include "BendsDialogue.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(DialogueChoiceUISubsystem)

UDialogueChoiceUISubsystem* UDialogueChoiceUISubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	return World ? World->GetSubsystem<UDialogueChoiceUISubsystem>() : nullptr;
}

bool UDialogueChoiceUISubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UDialogueChoiceUISubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	if (UBendsChoiceSubsystem* Choices = Collection.InitializeDependency<UBendsChoiceSubsystem>())
	{
		Choices->OnChoiceShown().AddUObject(this, &ThisClass::HandleShown);
		Choices->OnChoiceHidden().AddUObject(this, &ThisClass::HandleHidden);
	}
}

void UDialogueChoiceUISubsystem::Deinitialize()
{
	if (UBendsChoiceSubsystem* Choices = UBendsChoiceSubsystem::Get(this))
	{
		Choices->OnChoiceShown().RemoveAll(this);
		Choices->OnChoiceHidden().RemoveAll(this);
	}
	Widgets.Reset();
	ActiveWidget = nullptr;
	Super::Deinitialize();
}

void UDialogueChoiceUISubsystem::RegisterWidget(const FGameplayTag& Style, UDialogueChoiceWidget* Widget)
{
	if (Widget)
	{
		Widgets.Add(Style, Widget);
	}
}

void UDialogueChoiceUISubsystem::UnregisterWidget(UDialogueChoiceWidget* Widget)
{
	for (auto It = Widgets.CreateIterator(); It; ++It)
	{
		if (It->Value == Widget)
		{
			It.RemoveCurrent();
		}
	}
	if (ActiveWidget == Widget)
	{
		ActiveWidget = nullptr;
	}
}

void UDialogueChoiceUISubsystem::HandleShown(const FBendsChoiceRequest& Request)
{
	UDialogueChoiceWidget* Widget = ResolveWidget(Request.Style);
	if (!Widget)
	{
		UE_LOG(LogBendsDialogue, Warning, TEXT("[ChoiceUI] No widget for %s. Set DefaultChoiceWidgetClass or register one."), *Request.Style.ToString());
		return;
	}

	ActiveWidget = Widget;
	Widget->OnChoiceSelected.AddUniqueDynamic(this, &ThisClass::HandleWidgetSelected);
	Widget->ShowChoices(Request);
}

void UDialogueChoiceUISubsystem::HandleHidden()
{
	if (UDialogueChoiceWidget* Widget = ActiveWidget)
	{
		ActiveWidget = nullptr;
		Widget->OnChoiceSelected.RemoveDynamic(this, &ThisClass::HandleWidgetSelected);
		if (Widget->IsActive())
		{
			Widget->HideChoices(); // 時間切れや取り消しのとき
		}
	}
}

void UDialogueChoiceUISubsystem::HandleWidgetSelected(int32 ChoiceIndex)
{
	if (UBendsChoiceSubsystem* Choices = UBendsChoiceSubsystem::Get(this))
	{
		Choices->SelectIndex(ChoiceIndex);
	}
}

UDialogueChoiceWidget* UDialogueChoiceUISubsystem::ResolveWidget(const FGameplayTag& Style)
{
	const UBendsDialogueSettings* Settings = GetDefault<UBendsDialogueSettings>();

	// 1. その種類で登録されたもの、作ったもの
	if (const TObjectPtr<UDialogueChoiceWidget>* Found = Widgets.Find(Style))
	{
		if (IsValid(*Found))
		{
			return *Found;
		}
	}

	// 2. 設定の種類ごとのクラス
	if (const TSoftClassPtr<UDialogueChoiceWidget>* Class = Settings->ChoiceWidgetClasses.Find(Style))
	{
		if (UDialogueChoiceWidget* Created = CreateFromClass(Style, *Class))
		{
			return Created;
		}
	}

	// 3. 既定
	if (const TObjectPtr<UDialogueChoiceWidget>* Default = Widgets.Find(FGameplayTag()))
	{
		if (IsValid(*Default))
		{
			return *Default;
		}
	}
	return CreateFromClass(FGameplayTag(), Settings->DefaultChoiceWidgetClass);
}

UDialogueChoiceWidget* UDialogueChoiceUISubsystem::CreateFromClass(const FGameplayTag& Key, const TSoftClassPtr<UDialogueChoiceWidget>& Class)
{
	UClass* WidgetClass = Class.LoadSynchronous();
	APlayerController* Controller = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	if (!WidgetClass || !Controller)
	{
		return nullptr;
	}

	UDialogueChoiceWidget* Widget = CreateWidget<UDialogueChoiceWidget>(Controller, WidgetClass);
	if (!Widget)
	{
		return nullptr;
	}

	Widget->Initializer(Controller->GetPawn());
	Widget->AddToViewport(GetDefault<UBendsDialogueSettings>()->ChoiceWidgetZOrder);
	Widget->SetVisibility(ESlateVisibility::Hidden);
	Widgets.Add(Key, Widget);
	return Widget;
}

