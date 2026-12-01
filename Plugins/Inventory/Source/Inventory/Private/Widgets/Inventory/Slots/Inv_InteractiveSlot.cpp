#include "Widgets/Inventory/Slots/Inv_InteractiveSlot.h"
#include "ViewModels/Inv_GridSlotVM.h"
#include "ViewModels/Inv_SelectionVM.h"
#include "ViewModels/Inv_ItemVM.h"
#include "InventoryManagement/Utils/Inv_InventoryStatics.h"
#include "Widgets/Inventory/SlottedItems/Inv_SlottedItem.h"
#include "Components/NamedSlot.h"

// ============================================
// Lifecycle
// ============================================

void UInv_InteractiveSlot::NativeOnInitialized()
{
	Super::NativeOnInitialized();
}

// ============================================
// CanPlace Interface
// ============================================

bool UInv_InteractiveSlot::CanPlace_Implementation(UInv_ItemVM* ItemVM) const
{
	// Base InteractiveSlot accepts any item
	return ItemVM != nullptr;
}

bool UInv_InteractiveSlot::TryPlace(UInv_ItemVM* ItemVM)
{
	if (!CanPlace(ItemVM))
	{
		return false;
	}

	// Placement is now handled by Blueprint/external systems
	// This method just validates - actual placement logic lives elsewhere
	return true;
}

// ============================================
// ViewModel Binding
// ============================================

void UInv_InteractiveSlot::SetViewModel(UInv_GridSlotVM* InViewModel)
{
	if (InViewModel)
	{
		TileIndex = InViewModel->SlotIndex;

		// Copy brushes to ViewModel so it can return the correct one based on state
		InViewModel->Brush_Unoccupied = Brush_Unoccupied;
		InViewModel->Brush_Occupied = Brush_Occupied;
		InViewModel->Brush_Selected = Brush_Selected;
		InViewModel->Brush_Invalid = Brush_Invalid;

		// Force broadcast initial state so MVVM bindings update with correct brush
		InViewModel->BroadcastVisualState();

		// Notify Blueprint for binding setup (Blueprint stores the VM, not C++)
		OnViewModelSet(InViewModel);
	}
}

// ============================================
// SlottedItem Management
// ============================================

void UInv_InteractiveSlot::SetSlottedItem(UInv_SlottedItem* InSlottedItem)
{
	// Clear existing
	ClearSlottedItem();

	SlottedItemWidget = InSlottedItem;

	if (SlottedItemWidget)
	{
		// Add to named slot
		if (UNamedSlot* ContentSlot = GetContentSlot())
		{
			ContentSlot->AddChild(SlottedItemWidget);
		}
	}
}

void UInv_InteractiveSlot::ClearSlottedItem()
{
	if (SlottedItemWidget)
	{
		SlottedItemWidget->RemoveFromParent();
		SlottedItemWidget = nullptr;
	}
}

UInv_ItemVM* UInv_InteractiveSlot::GetItemVM() const
{
	if (SlottedItemWidget)
	{
		return SlottedItemWidget->GetItemViewModel();
	}
	return nullptr;
}

// ============================================
// UInv_FocusableWidget Overrides
// ============================================

void UInv_InteractiveSlot::HandleClicked()
{
	// Broadcast click event - InventoryGrid handles pickup/placement logic
	OnSlotClicked.Broadcast(TileIndex);
}

void UInv_InteractiveSlot::HandleHovered()
{
	if (UInv_SelectionVM* Selection = GetSelectionVM())
	{
		Selection->SetHoveredSlotByOrigin(TileIndex);
	}
}

void UInv_InteractiveSlot::HandleUnhovered()
{
	if (UInv_SelectionVM* Selection = GetSelectionVM())
	{
		Selection->SetHoveredSlotByOrigin(INDEX_NONE);
	}
}

void UInv_InteractiveSlot::HandleFocused()
{
	// Broadcast focus event for visual updates (hover highlighting, description panel)
	OnSlotFocused.Broadcast(TileIndex);
}

void UInv_InteractiveSlot::HandleUnfocused()
{
	OnSlotUnfocused.Broadcast(TileIndex);
}

void UInv_InteractiveSlot::HandleContextAction()
{
	// Broadcast context action with slot index and item (if any)
	// Parent widget (InventoryGrid) listens to show popup
	UInv_ItemVM* ItemInSlot = GetItemVM();
	UE_LOG(LogTemp, Log, TEXT("InteractiveSlot::HandleContextAction: TileIndex=%d, ItemInSlot=%s, OnContextAction bound=%s"),
		TileIndex,
		ItemInSlot ? *ItemInSlot->GetDisplayName().ToString() : TEXT("nullptr"),
		OnContextAction.IsBound() ? TEXT("YES") : TEXT("NO"));
	OnContextAction.Broadcast(TileIndex, ItemInSlot);
}

// ============================================
// Helper
// ============================================

UInv_SelectionVM* UInv_InteractiveSlot::GetSelectionVM()
{
	return UInv_InventoryStatics::GetLocalSelectionVM(this);
}
