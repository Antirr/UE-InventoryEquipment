#include "Widgets/Hotbar/Inv_HotbarWidget.h"
#include "Widgets/Hotbar/Inv_HotbarSlot.h"
#include "ViewModels/Inv_HotbarVM.h"
#include "ViewModels/Inv_HotbarSlotVM.h"
#include "Components/PanelWidget.h"
#include "Components/Image.h"
#include "Components/CanvasPanelSlot.h"
#include "Blueprint/WidgetTree.h"

UInv_HotbarWidget::UInv_HotbarWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

void UInv_HotbarWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
}

void UInv_HotbarWidget::NativeConstruct()
{
	Super::NativeConstruct();

	// Create slots if ViewModel is already set
	if (HotbarViewModel && SlotWidgets.Num() == 0)
	{
		CreateSlotWidgets();
	}
}

void UInv_HotbarWidget::SetHotbarViewModel(UInv_HotbarVM* InViewModel)
{
	// Unbind from old ViewModel
	if (HotbarViewModel)
	{
		HotbarViewModel->OnSelectionChanged.RemoveDynamic(this, &UInv_HotbarWidget::OnSelectionChanged);
	}

	HotbarViewModel = InViewModel;

	// Bind to new ViewModel
	if (HotbarViewModel)
	{
		HotbarViewModel->OnSelectionChanged.AddDynamic(this, &UInv_HotbarWidget::OnSelectionChanged);

		// Create slot widgets
		CreateSlotWidgets();

		// Update selection indicator
		UpdateSelectionIndicator();
	}

	// Notify Blueprint
	OnHotbarViewModelSet(HotbarViewModel);
}

TArray<UInv_HotbarSlot*> UInv_HotbarWidget::GetSlotWidgets() const
{
	TArray<UInv_HotbarSlot*> Result;
	for (const TObjectPtr<UInv_HotbarSlot>& SlotWidget : SlotWidgets)
	{
		if (SlotWidget)
		{
			Result.Add(SlotWidget);
		}
	}
	return Result;
}

UInv_HotbarSlot* UInv_HotbarWidget::GetSlotWidgetAt(int32 Index) const
{
	if (Index >= 0 && Index < SlotWidgets.Num())
	{
		return SlotWidgets[Index];
	}
	return nullptr;
}

void UInv_HotbarWidget::CreateSlotWidgets()
{
	// Clear existing slots
	for (UInv_HotbarSlot* ExistingSlot : SlotWidgets)
	{
		if (ExistingSlot)
		{
			ExistingSlot->RemoveFromParent();
		}
	}
	SlotWidgets.Empty();

	if (!Panel_Content || !HotbarViewModel || !SlotWidgetClass)
	{
		return;
	}

	// Clear the container
	Panel_Content->ClearChildren();

	// Create slot widgets for each slot in the ViewModel
	const int32 SlotCount = HotbarViewModel->GetSlotCount();
	SlotWidgets.Reserve(SlotCount);

	for (int32 i = 0; i < SlotCount; ++i)
	{
		UInv_HotbarSlot* SlotWidget = CreateWidget<UInv_HotbarSlot>(this, SlotWidgetClass);
		if (!SlotWidget)
		{
			continue;
		}

		// Set slot index
		SlotWidget->SetSlotIndex(i);

		// Bind to ViewModel
		UInv_HotbarSlotVM* SlotVM = HotbarViewModel->GetSlotAt(i);
		if (SlotVM)
		{
			SlotWidget->BindToViewModel(SlotVM);
		}

		// Add to container - layout/spacing is configured in Blueprint via Panel widget type
		Panel_Content->AddChild(SlotWidget);

		SlotWidgets.Add(SlotWidget);
	}
}

void UInv_HotbarWidget::UpdateSelectionIndicator()
{
	if (!Image_SelectionFrame || !HotbarViewModel)
	{
		return;
	}

	const uint8 SelectedIndex = HotbarViewModel->SelectedSlotIndex;

	// Get the slot widget for the selected index
	UInv_HotbarSlot* SelectedSlot = GetSlotWidgetAt(SelectedIndex);
	if (!SelectedSlot)
	{
		Image_SelectionFrame->SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	Image_SelectionFrame->SetVisibility(ESlateVisibility::HitTestInvisible);

	// Position the selection frame over the selected slot
	// Get the actual position from the slot widget's geometry
	// This works with any Panel widget type (HorizontalBox, VerticalBox, Grid, etc.)
	if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(Image_SelectionFrame->Slot))
	{
		// Get the slot's position within our widget
		const FGeometry SlotGeometry = SelectedSlot->GetCachedGeometry();
		const FVector2D SlotPosition = SlotGeometry.GetAbsolutePosition() - GetCachedGeometry().GetAbsolutePosition();
		const FVector2D SlotLocalSize = SlotGeometry.GetLocalSize();

		CanvasSlot->SetPosition(SlotPosition);
		CanvasSlot->SetSize(SlotLocalSize);
	}
}

void UInv_HotbarWidget::OnSelectionChanged(uint8 NewIndex)
{
	UpdateSelectionIndicator();
}
