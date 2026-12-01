#include "Widgets/Inventory/GridSlots/Inv_GridSlot.h"
#include "ViewModels/Inv_GridSlotVM.h"
#include "ViewModels/Inv_SelectionVM.h"
#include "InventoryManagement/Utils/Inv_InventoryStatics.h"
#include "Components/Image.h"

void UInv_GridSlot::NativeOnInitialized()
{
	Super::NativeOnInitialized();
}

// ============================================
// UInv_FocusableWidget Overrides
// ============================================

void UInv_GridSlot::HandleClicked()
{
	// Broadcast click event - the parent grid handles item pickup/placement
	OnGridSlotFocused.Broadcast(TileIndex);
}

void UInv_GridSlot::HandleHovered()
{
	if (UInv_SelectionVM* Selection = GetSelectionVM())
	{
		// Notify SelectionVM of hover with origin slot index
		// SelectionVM handles multi-slot highlighting via ActiveContainer
		if (BoundViewModel)
		{
			int32 OriginSlotIndex = BoundViewModel->OriginSlotIndex;
			// Use origin if this slot is part of a multi-slot item, otherwise use TileIndex
			Selection->SetHoveredSlotByOrigin(OriginSlotIndex != INDEX_NONE ? OriginSlotIndex : TileIndex);
		}
	}
}

void UInv_GridSlot::HandleUnhovered()
{
	// Notify SelectionVM to clear hover state
	if (UInv_SelectionVM* Selection = GetSelectionVM())
	{
		Selection->SetHoveredSlotByOrigin(INDEX_NONE);
	}
}

void UInv_GridSlot::HandleFocused()
{
	// Update ViewModel focus state
	if (BoundViewModel)
	{
		BoundViewModel->SetFocused(true);
	}

	// Broadcast focus event
	OnGridSlotFocused.Broadcast(TileIndex);
}

void UInv_GridSlot::HandleUnfocused()
{
	// Update ViewModel focus state
	if (BoundViewModel)
	{
		BoundViewModel->SetFocused(false);
	}

	// Broadcast unfocus event
	OnGridSlotUnfocused.Broadcast(TileIndex);
}

void UInv_GridSlot::HandleContextAction()
{
	// Broadcast context action - handled by parent grid or Blueprint
	OnGridSlotFocused.Broadcast(TileIndex);
}

// ============================================
// ViewModel Binding
// ============================================

void UInv_GridSlot::BindToViewModel(UInv_GridSlotVM* InViewModel)
{
	BoundViewModel = InViewModel;

	if (BoundViewModel)
	{
		TileIndex = BoundViewModel->SlotIndex;

		// Copy brushes to ViewModel so it can return the correct one based on state
		BoundViewModel->Brush_Unoccupied = Brush_Unoccupied;
		BoundViewModel->Brush_Occupied = Brush_Occupied;
		BoundViewModel->Brush_Selected = Brush_Selected;
		BoundViewModel->Brush_Invalid = Brush_Invalid;

		// Force broadcast initial state so MVVM bindings update with correct brush
		BoundViewModel->BroadcastVisualState();

		// Notify Blueprint for binding setup
		OnViewModelSet(InViewModel);
	}
}

// ============================================
// State Query
// ============================================

EInv_GridSlotState UInv_GridSlot::GetGridSlotState() const
{
	if (BoundViewModel)
	{
		return BoundViewModel->SlotState;
	}
	return EInv_GridSlotState::Unoccupied;
}

// ============================================
// Helper
// ============================================

UInv_SelectionVM* UInv_GridSlot::GetSelectionVM()
{
	if (!CachedSelectionVM)
	{
		CachedSelectionVM = UInv_InventoryStatics::GetLocalSelectionVM(this);
	}
	return CachedSelectionVM;
}
