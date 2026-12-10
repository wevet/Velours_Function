// Copyright 2022 wevet works All Rights Reserved.

#include "UI/DialogueChoiceWidget.h"
#include "UI/DialogueChoiceItemWidget.h"
#include "BendsDialogue.h"
#include "Components/Border.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(DialogueChoiceWidget)

namespace DialogueChoiceWidget
{
	// 画面に出す位置の数（Up、Down、Left、Right。Timeout は出さない）
	constexpr int32 NumSlots = 4;
}


void UDialogueChoiceWidget::NativeConstruct()
{
	Super::NativeConstruct();

	FadeOutFinishedDelegate.BindDynamic(this, &ThisClass::OnFadeOutFinished);
}


void UDialogueChoiceWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (!bActive || HoldingIndex == INDEX_NONE || HoldRequired <= 0.f)
	{
		return;
	}

	HoldElapsed += InDeltaTime;
	const float Progress = FMath::Clamp(HoldElapsed / HoldRequired, 0.f, 1.f);

	for (int32 SlotIndex = 0; SlotIndex < DialogueChoiceWidget::NumSlots; ++SlotIndex)
	{
		UDialogueChoiceItemWidget* Item = GetItemForSlot((EBendsChoiceSlot)SlotIndex);
		if (Item && Item->GetChoiceIndex() == HoldingIndex)
		{
			Item->SetHoldProgress(Progress);
			break;
		}
	}

	if (Progress >= 1.f)
	{
		const int32 Committed = HoldingIndex;
		HoldingIndex = INDEX_NONE;
		HoldElapsed = 0.f;
		CommitIndex(Committed);
	}
}

void UDialogueChoiceWidget::Initializer(APawn* NewPlayerCharacter)
{
	PlayerCharacter = NewPlayerCharacter;
}

void UDialogueChoiceWidget::ShowChoices(const FBendsChoiceRequest& Request)
{
	Choices = Request.Options;
	bActive = Choices.ContainsByPredicate([](const FBendsChoiceOption& Option) { return Option.Slot != EBendsChoiceSlot::Timeout; });

	if (!bActive)
	{
		HideChoices();
		return;
	}

	HoldRequired = Request.HoldTime > 0.f ? Request.HoldTime : DefaultHoldTime;

	// 最初は無選択。誤って決定キーを押しても何も起きない
	HighlightIndex = INDEX_NONE;
	HoldingIndex = INDEX_NONE;
	HoldElapsed = 0.f;

	BuildSlotMapping();
	RefreshItems();

	if (CenterMarker)
	{
		CenterMarker->SetVisibility(ESlateVisibility::HitTestInvisible);
	}

	SetVisibility(ESlateVisibility::HitTestInvisible);

	// フェードアウト中だった場合に備えて止める
	if (FadeOutAnim)
	{
		UnbindAllFromAnimationFinished(FadeOutAnim);
		StopAnimation(FadeOutAnim);
	}

	if (FadeInAnim)
	{
		PlayAnimation(FadeInAnim);
	}
	else
	{
		SetRenderOpacity(1.f);
	}
}


void UDialogueChoiceWidget::HideChoices()
{
	bActive = false;
	HighlightIndex = INDEX_NONE;
	HoldingIndex = INDEX_NONE;
	HoldElapsed = 0.f;

	if (FadeInAnim)
	{
		StopAnimation(FadeInAnim);
	}

	if (FadeOutAnim)
	{
		BindToAnimationFinished(FadeOutAnim, FadeOutFinishedDelegate);
		PlayAnimation(FadeOutAnim);
	}
	else
	{
		OnFadeOutFinished();
	}

}

void UDialogueChoiceWidget::OnFadeOutFinished()
{
	if (FadeOutAnim)
	{
		UnbindAllFromAnimationFinished(FadeOutAnim);
	}

	Choices.Reset();
	SlotToChoice.Reset();

	for (int32 SlotIndex = 0; SlotIndex < DialogueChoiceWidget::NumSlots; ++SlotIndex)
	{
		if (UDialogueChoiceItemWidget* Item = GetItemForSlot((EBendsChoiceSlot)SlotIndex))
		{
			Item->ClearItem();
		}
	}

	if (CenterMarker)
	{
		CenterMarker->SetVisibility(ESlateVisibility::Hidden);
	}

	SetVisibility(ESlateVisibility::Hidden);
}

void UDialogueChoiceWidget::BuildSlotMapping()
{
	SlotToChoice.Init(INDEX_NONE, DialogueChoiceWidget::NumSlots);

	// 位置は依頼の中で決まっている（自動の並べ方は UBendsChoiceSubsystem で済んでいる）
	for (int32 Index = 0; Index < Choices.Num(); ++Index)
	{
		const int32 SlotIndex = static_cast<int32>(Choices[Index].Slot);
		if (SlotIndex >= DialogueChoiceWidget::NumSlots)
		{
			continue; // Timeout
		}
		if (SlotToChoice[SlotIndex] != INDEX_NONE)
		{
			UE_LOG(LogBendsDialogue, Warning, TEXT("[ChoiceWidget] Slot %d is used twice."), SlotIndex);
			continue;
		}
		SlotToChoice[SlotIndex] = Index;
	}
}

UDialogueChoiceItemWidget* UDialogueChoiceWidget::GetItemForSlot(const EBendsChoiceSlot InSlot) const
{
	switch (InSlot)
	{
	case EBendsChoiceSlot::Up:
		return ItemUp;
	case EBendsChoiceSlot::Down:
		return ItemDown;
	case EBendsChoiceSlot::Left:
		return ItemLeft;
	case EBendsChoiceSlot::Right:
		return ItemRight;
	default:
		return nullptr;
	}
}

int32 UDialogueChoiceWidget::GetChoiceIndexForSlot(const EBendsChoiceSlot InSlot) const
{
	return SlotToChoice.IsValidIndex((int32)InSlot) ? SlotToChoice[(int32)InSlot] : INDEX_NONE;
}

void UDialogueChoiceWidget::RefreshItems()
{
	for (int32 SlotIndex = 0; SlotIndex < DialogueChoiceWidget::NumSlots; ++SlotIndex)
	{
		const EBendsChoiceSlot CurrentSlot = (EBendsChoiceSlot)SlotIndex;

		UDialogueChoiceItemWidget* Item = GetItemForSlot(CurrentSlot);
		if (!Item)
		{
			continue;
		}

		const int32 Index = GetChoiceIndexForSlot(CurrentSlot);
		if (Choices.IsValidIndex(Index))
		{
			Item->Setup(Index, CurrentSlot, Choices[Index].Text);
		}
		else
		{
			Item->ClearItem();
		}
	}
}

void UDialogueChoiceWidget::ApplyHighlight()
{
	for (int32 SlotIndex = 0; SlotIndex < DialogueChoiceWidget::NumSlots; ++SlotIndex)
	{
		UDialogueChoiceItemWidget* Item = GetItemForSlot((EBendsChoiceSlot)SlotIndex);
		if (!Item)
		{
			continue;
		}

		Item->SetHighlighted(Item->IsAssigned() && Item->GetChoiceIndex() == HighlightIndex);
	}
}

void UDialogueChoiceWidget::HighlightSlot(const EBendsChoiceSlot InSlot)
{
	if (!bActive)
	{
		return;
	}

	const int32 ChoiceIndex = GetChoiceIndexForSlot(InSlot);
	if (!Choices.IsValidIndex(ChoiceIndex) || HighlightIndex == ChoiceIndex)
	{
		return;
	}

	// ハイライトが移ったらホールドは中断する
	EndConfirmHold();

	HighlightIndex = ChoiceIndex;
	ApplyHighlight();
}

void UDialogueChoiceWidget::BeginConfirmHold()
{
	if (!bActive || !Choices.IsValidIndex(HighlightIndex))
	{
		return;
	}

	if (HoldRequired <= 0.f)
	{
		CommitIndex(HighlightIndex);
		return;
	}

	HoldingIndex = HighlightIndex;
	HoldElapsed = 0.f;
}

void UDialogueChoiceWidget::EndConfirmHold()
{
	if (HoldingIndex == INDEX_NONE)
	{
		return;
	}

	for (int32 SlotIndex = 0; SlotIndex < DialogueChoiceWidget::NumSlots; ++SlotIndex)
	{
		UDialogueChoiceItemWidget* Item = GetItemForSlot((EBendsChoiceSlot)SlotIndex);
		if (Item && Item->GetChoiceIndex() == HoldingIndex)
		{
			Item->SetHoldProgress(0.f);
			break;
		}
	}

	HoldingIndex = INDEX_NONE;
	HoldElapsed = 0.f;
}

void UDialogueChoiceWidget::CommitIndex(const int32 ChoiceIndex)
{
	if (!Choices.IsValidIndex(ChoiceIndex))
	{
		return;
	}

	// 二重入力を防ぐため、先に閉じる
	HideChoices();

	OnChoiceSelected.Broadcast(ChoiceIndex);
}

