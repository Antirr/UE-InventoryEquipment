#include "Widgets/Inventory/SlottedItems/Inv_SlottedItem.h"
#include "ViewModels/Inv_ItemVM.h"
#include "ViewModels/Inv_SelectionVM.h"
#include "ViewModels/Inv_HotbarSlotVM.h"
#include "InventoryManagement/Utils/Inv_InventoryStatics.h"

void UInv_SlottedItem::NativeOnInitialized()
{
	Super::NativeOnInitialized();
}

// ============================================
// ViewModel Binding
// ============================================

void UInv_SlottedItem::SetItemViewModel(UInv_ItemVM* InViewModel)
{
	if (ItemViewModel && !InViewModel)
	{
		// Clearing the ViewModel
		ItemViewModel = nullptr;
		OnItemViewModelCleared();
	}
	else if (InViewModel)
	{
		ItemViewModel = InViewModel;
		// Update grid index from ViewModel
		GridIndex = ItemViewModel->SlotIndex;
		OnItemViewModelSet(InViewModel);
	}
}

UInv_InventoryItem* UInv_SlottedItem::GetInventoryItem() const
{
	if (ItemViewModel)
	{
		return ItemViewModel->GetInventoryItem();
	}
	return nullptr;
}

void UInv_SlottedItem::SetHotbarSlotVM(UInv_HotbarSlotVM* InHotbarSlotVM)
{
	HotbarSlotVM = InHotbarSlotVM;
}

// ============================================
// Helper
// ============================================

UInv_SelectionVM* UInv_SlottedItem::GetSelectionVM()
{
	if (!CachedSelectionVM)
	{
		CachedSelectionVM = UInv_InventoryStatics::GetLocalSelectionVM(this);
	}
	return CachedSelectionVM;
}

// ============================================
// UInv_FocusableWidget Overrides
// ============================================

void UInv_SlottedItem::HandleClicked()
{
	// Broadcast generic click event for external listeners
	OnSlottedItemClicked.Broadcast(this);

	switch (ClickMode)
	{
	case EInv_SlottedItemClickMode::PickUp:
		HandleClickPickUp();
		break;

	case EInv_SlottedItemClickMode::Activate:
		HandleClickActivate();
		break;

	case EInv_SlottedItemClickMode::Equip:
		HandleClickEquip();
		break;

	case EInv_SlottedItemClickMode::Disabled:
		// Do nothing
		break;
	}
}

void UInv_SlottedItem::HandleContextAction()
{
	// Only show popup if allowed
	if (!bAllowContextMenu)
	{
		return;
	}

	// Broadcast for Blueprint/external systems to handle popup
	// The popup is now managed by individual widgets, not SelectionVM
	OnContextAction.Broadcast(this, ItemViewModel);
}

void UInv_SlottedItem::HandleHovered()
{
	// Only update selection if hover description is enabled
	if (!bShowDescriptionOnHover)
	{
		return;
	}

	// Update SelectionVM - this triggers OnLocalSelectionChanged which
	// SpatialInventory listens to for showing ItemDescription
	if (UInv_SelectionVM* Selection = GetSelectionVM())
	{
		if (ItemViewModel)
		{
			Selection->SetSelectedItem(ItemViewModel);
		}
	}
}

void UInv_SlottedItem::HandleUnhovered()
{
	// Only clear selection if hover description is enabled
	if (!bShowDescriptionOnHover)
	{
		return;
	}

	// Clear selection via SelectionVM - SpatialInventory reacts to selection changes
	if (UInv_SelectionVM* Selection = GetSelectionVM())
	{
		Selection->SetSelectedItem(nullptr);
	}
}

void UInv_SlottedItem::HandleFocused()
{
	// Update SelectionVM - focus selects the item (gamepad navigation)
	if (bShowDescriptionOnHover)
	{
		if (UInv_SelectionVM* Selection = GetSelectionVM())
		{
			if (ItemViewModel)
			{
				Selection->SetSelectedItem(ItemViewModel);
			}
		}
	}

	// Broadcast focus event
	OnSlottedItemFocused.Broadcast(GridIndex);
}

void UInv_SlottedItem::HandleUnfocused()
{
	// Note: Don't clear SelectedItem on unfocus - it persists until another item is selected

	// Broadcast unfocus event
	OnSlottedItemUnfocused.Broadcast(GridIndex);
}

// ============================================
// Click Mode Handlers
// ============================================

void UInv_SlottedItem::HandleClickPickUp()
{
	// NOTE: HandleClicked() already broadcasts OnSlottedItemClicked before calling this.
	// The InventoryGrid's HandleSlottedItemClicked handles:
	// - Pickup (when not holding an item)
	// - Stack/swap logic (when holding an item)
	//
	// This function is intentionally empty - all pickup logic is handled by the grid
	// in response to the broadcast from HandleClicked().
}

void UInv_SlottedItem::HandleClickActivate()
{
	// Activate/use the item
	if (HotbarSlotVM)
	{
		// Use the hotbar's use function
		HotbarSlotVM->RequestUse();
	}

	// Broadcast activation event for Blueprint handling
	if (ItemViewModel)
	{
		OnItemActivated.Broadcast(ItemViewModel);
	}
}

void UInv_SlottedItem::HandleClickEquip()
{
	// Broadcast for Blueprint to handle equipping
	// The EquipSlot widget or Blueprint can respond to this
	if (ItemViewModel)
	{
		OnItemActivated.Broadcast(ItemViewModel);
	}
}
