#include "ViewModels/Inv_HotbarSlotVM.h"
#include "ViewModels/Inv_HotbarVM.h"
#include "ViewModels/Inv_ItemVM.h"
#include "ViewModels/Inv_SelectionVM.h"
#include "Items/Inv_InventoryItem.h"
#include "Engine/Texture2D.h"

void UInv_HotbarSlotVM::InitializeSlot(uint8 InSlotIndex, UInv_HotbarVM* InOwner)
{
	SlotIndex = InSlotIndex;
	OwningHotbar = InOwner;
	bIsOccupied = false;
	bIsSelected = false;
	ItemVM = nullptr;
}

void UInv_HotbarSlotVM::UpdateFromItem(UInv_ItemVM* InItemVM)
{
	ItemVM = InItemVM;
	bIsOccupied = ItemVM != nullptr;

	BroadcastVisualChanges();
	OnContentChanged.Broadcast(this, ItemVM);
}

void UInv_HotbarSlotVM::ClearSlot()
{
	UpdateFromItem(nullptr);
}

// ============================================
// Keybind Text
// ============================================

FText UInv_HotbarSlotVM::GetKeybindText() const
{
	// Slot 0-8 = Keys 1-9, Slot 9 = Key 0
	if (SlotIndex < 9)
	{
		return FText::AsNumber(SlotIndex + 1);
	}
	else if (SlotIndex == 9)
	{
		return FText::FromString(TEXT("0"));
	}
	return FText::GetEmpty();
}

// ============================================
// Selection State
// ============================================

void UInv_HotbarSlotVM::SetSelected(bool bSelected)
{
	if (bIsSelected != bSelected)
	{
		bIsSelected = bSelected;
		BroadcastFieldValueChanged(ThisClass::FFieldNotificationClassDescriptor::bIsSelected);
		BroadcastFieldValueChanged(ThisClass::FFieldNotificationClassDescriptor::GetSelectionVisibility);
	}
}

// ============================================
// Visual Getters
// ============================================

UTexture2D* UInv_HotbarSlotVM::GetIcon() const
{
	if (ItemVM)
	{
		return ItemVM->Icon;
	}
	return nullptr;
}

FSlateBrush UInv_HotbarSlotVM::GetIconBrush() const
{
	if (ItemVM)
	{
		return ItemVM->GetIconBrush();
	}

	FSlateBrush EmptyBrush;
	EmptyBrush.DrawAs = ESlateBrushDrawType::NoDrawType;
	return EmptyBrush;
}

FText UInv_HotbarSlotVM::GetStackCountText() const
{
	if (ItemVM)
	{
		return ItemVM->GetStackCountText();
	}
	return FText::GetEmpty();
}

ESlateVisibility UInv_HotbarSlotVM::GetStackCountVisibility() const
{
	if (ItemVM)
	{
		return ItemVM->GetStackCountVisibility();
	}
	return ESlateVisibility::Collapsed;
}

ESlateVisibility UInv_HotbarSlotVM::GetSelectionVisibility() const
{
	return bIsSelected ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed;
}

ESlateVisibility UInv_HotbarSlotVM::GetIconVisibility() const
{
	return bIsOccupied ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed;
}

// ============================================
// Actions
// ============================================

void UInv_HotbarSlotVM::RequestSelect()
{
	if (OwningHotbar.IsValid())
	{
		OwningHotbar->SelectSlot(SlotIndex);
	}
}

void UInv_HotbarSlotVM::RequestUse()
{
	if (OwningHotbar.IsValid())
	{
		OwningHotbar->UseSlot(SlotIndex);
	}
}

void UInv_HotbarSlotVM::RequestClear()
{
	if (OwningHotbar.IsValid())
	{
		OwningHotbar->ClearSlot(SlotIndex);
	}
}

// ============================================
// Internal
// ============================================

void UInv_HotbarSlotVM::BroadcastVisualChanges()
{
	// Broadcast changes for UPROPERTY fields with FieldNotify
	BroadcastFieldValueChanged(ThisClass::FFieldNotificationClassDescriptor::ItemVM);
	BroadcastFieldValueChanged(ThisClass::FFieldNotificationClassDescriptor::bIsOccupied);
	// Note: Function getters (GetIcon, GetIconBrush, etc.) are not FieldNotify properties
	// They will update when the widget re-queries them based on ItemVM/bIsOccupied changes
}

// ============================================
// SelectionVM Integration
// ============================================

bool UInv_HotbarSlotVM::HandleClick(UInv_SelectionVM* SelectionVM, bool bReadOnly)
{
	if (!OwningHotbar.IsValid())
	{
		return false;
	}

	// Always select this slot on click
	RequestSelect();

	// If read-only, we're done
	if (bReadOnly)
	{
		return true;
	}

	// Only allow drag operations in Inventory mode
	if (!OwningHotbar->IsInventoryMode())
	{
		return true;
	}

	if (!SelectionVM)
	{
		return true;
	}

	// Check if we're holding an item
	if (SelectionVM->HasPickedUpItem())
	{
		// Get the picked up item
		UInv_ItemVM* PickedUpItemVM = SelectionVM->PickedUpItem;
		if (PickedUpItemVM)
		{
			UInv_InventoryItem* InventoryItem = PickedUpItemVM->GetInventoryItem();
			if (InventoryItem)
			{
				// Assign the item to this slot
				OwningHotbar->AssignItemToSlot(InventoryItem, SlotIndex);

				// Clear the picked up state
				SelectionVM->ClearPickedUpItem();
			}
		}
		return true;
	}

	// Not holding an item - check if we can pick up from this slot
	if (bIsOccupied && ItemVM)
	{
		// Pick up the item for dragging
		// Note: This doesn't remove from hotbar, just enables dragging
		SelectionVM->SetPickedUpItem(ItemVM);
	}

	return true;
}

void UInv_HotbarSlotVM::HandleHover(UInv_SelectionVM* SelectionVM, bool bReadOnly)
{
	if (bReadOnly || !SelectionVM)
	{
		return;
	}

	// Check if we're holding an item
	if (SelectionVM->HasPickedUpItem())
	{
		bIsDropTarget = true;
		bCanAcceptDrop = CanAcceptPickedUpItem(SelectionVM);

		BroadcastFieldValueChanged(ThisClass::FFieldNotificationClassDescriptor::bIsDropTarget);
		BroadcastFieldValueChanged(ThisClass::FFieldNotificationClassDescriptor::bCanAcceptDrop);
	}
}

void UInv_HotbarSlotVM::HandleUnhover()
{
	if (bIsDropTarget)
	{
		bIsDropTarget = false;
		bCanAcceptDrop = false;

		BroadcastFieldValueChanged(ThisClass::FFieldNotificationClassDescriptor::bIsDropTarget);
		BroadcastFieldValueChanged(ThisClass::FFieldNotificationClassDescriptor::bCanAcceptDrop);
	}
}

bool UInv_HotbarSlotVM::CanAcceptPickedUpItem(UInv_SelectionVM* SelectionVM) const
{
	if (!OwningHotbar.IsValid() || !SelectionVM)
	{
		return false;
	}

	// Only accept items in Inventory mode
	if (!OwningHotbar->IsInventoryMode())
	{
		return false;
	}

	// Must be holding an item
	if (!SelectionVM->HasPickedUpItem())
	{
		return false;
	}

	// Always can drop (will either assign or swap)
	return true;
}

ESlateVisibility UInv_HotbarSlotVM::GetDropPreviewVisibility() const
{
	return bIsDropTarget ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed;
}
