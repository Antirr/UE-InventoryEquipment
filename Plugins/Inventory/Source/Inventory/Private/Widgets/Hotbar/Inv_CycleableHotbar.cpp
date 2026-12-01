#include "Widgets/Hotbar/Inv_CycleableHotbar.h"
#include "Widgets/Hotbar/Inv_HotbarSlot.h"
#include "ViewModels/Inv_HotbarVM.h"
#include "ViewModels/Inv_HotbarSlotVM.h"
#include "Components/Image.h"

UInv_CycleableHotbar::UInv_CycleableHotbar(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// Cycleable hotbar is always read-only from mouse perspective
	bReadOnly = true;
}

void UInv_CycleableHotbar::CycleNext()
{
	if (HotbarViewModel)
	{
		HotbarViewModel->CycleNext();
	}
}

void UInv_CycleableHotbar::CyclePrevious()
{
	if (HotbarViewModel)
	{
		HotbarViewModel->CyclePrevious();
	}
}

UInv_HotbarSlotVM* UInv_CycleableHotbar::GetPreviousSlotVM() const
{
	if (HotbarViewModel)
	{
		return HotbarViewModel->GetPreviousSlot();
	}
	return nullptr;
}

UInv_HotbarSlotVM* UInv_CycleableHotbar::GetCurrentSlotVM() const
{
	if (HotbarViewModel)
	{
		return HotbarViewModel->GetCurrentSlot();
	}
	return nullptr;
}

UInv_HotbarSlotVM* UInv_CycleableHotbar::GetNextSlotVM() const
{
	if (HotbarViewModel)
	{
		return HotbarViewModel->GetNextSlot();
	}
	return nullptr;
}

void UInv_CycleableHotbar::CreateSlotWidgets()
{
	// For cycleable hotbar, we DON'T create dynamic slots
	// Instead, we use the fixed Slot_Previous, Slot_Current, Slot_Next widgets
	// that are bound in Blueprint

	// Bind to cycle event
	if (HotbarViewModel)
	{
		HotbarViewModel->OnCycled.AddDynamic(this, &UInv_CycleableHotbar::OnCycled);
	}

	// Update the visible slots immediately
	UpdateVisibleSlots();
}

void UInv_CycleableHotbar::UpdateSelectionIndicator()
{
	// No moving indicator for cycleable hotbar
	// The "current" slot IS the indicator
	// Hide the selection frame if it exists
	if (Image_SelectionFrame)
	{
		Image_SelectionFrame->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UInv_CycleableHotbar::OnSelectionChanged(uint8 NewIndex)
{
	// When selection changes, update which items are displayed
	UpdateVisibleSlots();
}

void UInv_CycleableHotbar::UpdateVisibleSlots()
{
	if (!HotbarViewModel)
	{
		return;
	}

	// Bind current slot
	if (Slot_Current)
	{
		UInv_HotbarSlotVM* CurrentVM = GetCurrentSlotVM();
		Slot_Current->BindToViewModel(CurrentVM);
		Slot_Current->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	}

	// Bind previous slot (if visible and widget exists)
	if (Slot_Prev)
	{
		if (bShowPreviousItem && VisibleSlotCount >= 3)
		{
			UInv_HotbarSlotVM* PrevVM = GetPreviousSlotVM();
			Slot_Prev->BindToViewModel(PrevVM);
			Slot_Prev->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		}
		else
		{
			Slot_Prev->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	// Bind next slot (if visible and widget exists)
	if (Slot_Next)
	{
		if (bShowNextItem && VisibleSlotCount >= 2)
		{
			UInv_HotbarSlotVM* NextVM = GetNextSlotVM();
			Slot_Next->BindToViewModel(NextVM);
			Slot_Next->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		}
		else
		{
			Slot_Next->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
}

void UInv_CycleableHotbar::OnCycled(int32 Direction)
{
	// Items have cycled, update the display
	UpdateVisibleSlots();
}
