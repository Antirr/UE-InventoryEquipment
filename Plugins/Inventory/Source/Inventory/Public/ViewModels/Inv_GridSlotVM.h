#pragma once

#include "CoreMinimal.h"
#include "ViewModels/Inv_ViewModelBase.h"
#include "Styling/SlateBrush.h"
#include "Inv_GridSlotVM.generated.h"

class UInv_ItemContainerVM;

/**
 * Visual state of a grid slot.
 * Four mutually exclusive states for slot appearance.
 * Hover state is tracked separately via bIsHovered flag.
 */
UENUM(BlueprintType)
enum class EInv_GridSlotState : uint8
{
	Unoccupied,  // Empty slot, no item
	Occupied,    // Has an item displayed
	Selected,    // Highlighted (hover/focus on occupied, or valid drop target)
	Invalid      // Invalid drop target (red highlight)
};

class UInv_ItemVM;

/**
 * ViewModel representing a single grid slot in the inventory.
 *
 * Tracks both visual state AND what item is currently displayed here.
 * Note: OccupyingItem represents what's DISPLAYED after category filtering,
 * not necessarily the item's storage position (ItemVM.SlotIndex).
 *
 * State Model:
 * - Unoccupied: Empty slot, no item displayed
 * - Occupied: Has an item displayed (default for slots with items)
 * - Selected: Highlighted state (hover/focus on occupied slot, or valid drop target)
 * - Invalid: Invalid drop target (red highlight)
 *
 * The Selected state is transient - when hover/focus leaves, slot returns to Occupied.
 * bIsHovered/bIsFocused track input state independently of visual state.
 */
UCLASS(BlueprintType)
class INVENTORY_API UInv_GridSlotVM : public UInv_ViewModelBase
{
	GENERATED_BODY()

public:
	/** Initialize with slot index and optional owner container */
	void InitializeSlot(int32 InSlotIndex, UInv_ItemContainerVM* InOwningContainer = nullptr);

	/** Set the owning container for this slot */
	void SetOwningContainer(UInv_ItemContainerVM* InContainer);

	/** Get the container that owns this slot */
	UFUNCTION(BlueprintPure, Category = "GridSlot")
	UInv_ItemContainerVM* GetOwningContainer() const;

	// ============================================
	// Slot Properties (FieldNotify for binding)
	// ============================================

	/** Index of this slot in the grid */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "GridSlot")
	int32 SlotIndex = INDEX_NONE;

	/** Current visual state of the slot */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "GridSlot")
	EInv_GridSlotState SlotState = EInv_GridSlotState::Unoccupied;

	/** Whether this slot is currently focused (keyboard/gamepad) */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "GridSlot")
	bool bIsFocused = false;

	/** Whether this slot is currently hovered (mouse) */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "GridSlot")
	bool bIsHovered = false;

	/** Reference to the container that owns this slot */
	UPROPERTY(BlueprintReadOnly, Category = "GridSlot")
	TWeakObjectPtr<UInv_ItemContainerVM> OwningContainer;

	// ============================================
	// Occupancy Tracking (display state, not storage)
	// ============================================

	/** Item currently displayed in this slot (after filtering). Null = empty. */
	UPROPERTY(BlueprintReadOnly, Category = "GridSlot|Occupancy")
	TWeakObjectPtr<UInv_ItemVM> OccupyingItem;

	/** For secondary cells of multi-slot items, the origin slot index. INDEX_NONE for origin or empty. */
	UPROPERTY(BlueprintReadOnly, Category = "GridSlot|Occupancy")
	int32 OriginSlotIndex = INDEX_NONE;

	/** Set the occupying item for this slot (call when filter changes or item placed) */
	UFUNCTION(BlueprintCallable, Category = "GridSlot|Occupancy")
	void SetOccupyingItem(UInv_ItemVM* InItem, int32 InOriginSlotIndex);

	/** Clear the occupancy (call when item removed or filter hides it) */
	UFUNCTION(BlueprintCallable, Category = "GridSlot|Occupancy")
	void ClearOccupancy();

	/** Get the item currently displayed in this slot */
	UFUNCTION(BlueprintPure, Category = "GridSlot|Occupancy")
	UInv_ItemVM* GetOccupyingItem() const;

	/** Check if this slot has an item displayed (based on OccupyingItem, not SlotState) */
	UFUNCTION(BlueprintPure, Category = "GridSlot|Occupancy")
	bool HasDisplayedItem() const { return OccupyingItem.IsValid(); }

	/** Check if this is a secondary cell of a multi-slot item */
	UFUNCTION(BlueprintPure, Category = "GridSlot|Occupancy")
	bool IsSecondaryCell() const { return OriginSlotIndex != INDEX_NONE && OriginSlotIndex != SlotIndex; }

	/** Check if this is the origin cell of an item (or empty) */
	UFUNCTION(BlueprintPure, Category = "GridSlot|Occupancy")
	bool IsOriginCell() const { return OriginSlotIndex == INDEX_NONE || OriginSlotIndex == SlotIndex; }

	// ============================================
	// Brush Configuration (set from widget)
	// ============================================

	/** Brush for unoccupied/empty state */
	UPROPERTY(BlueprintReadWrite, Category = "GridSlot|Brushes")
	FSlateBrush Brush_Unoccupied;

	/** Brush for occupied state (has item) */
	UPROPERTY(BlueprintReadWrite, Category = "GridSlot|Brushes")
	FSlateBrush Brush_Occupied;

	/** Brush for selected state (hover/focus on occupied, or valid drop target) */
	UPROPERTY(BlueprintReadWrite, Category = "GridSlot|Brushes")
	FSlateBrush Brush_Selected;

	/** Brush for invalid drop target state */
	UPROPERTY(BlueprintReadWrite, Category = "GridSlot|Brushes")
	FSlateBrush Brush_Invalid;

	// ============================================
	// FieldNotify Getters (derived from state)
	// ============================================

	/** Get the current brush based on slot state */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "GridSlot|Visual")
	FSlateBrush GetCurrentBrush() const;

	// ============================================
	// State Setters
	// ============================================

	/** Set the slot state */
	UFUNCTION(BlueprintCallable, Category = "GridSlot")
	void SetSlotState(EInv_GridSlotState NewState);

	/** Set focus state */
	UFUNCTION(BlueprintCallable, Category = "GridSlot")
	void SetFocused(bool bNewFocused);

	/** Set hover state */
	UFUNCTION(BlueprintCallable, Category = "GridSlot")
	void SetHovered(bool bNewHovered);

	/** Set highlight state for placement preview (sets Selected or Invalid) */
	UFUNCTION(BlueprintCallable, Category = "GridSlot")
	void SetHighlighted(bool bValid);

	/** Force broadcast all visual properties (call after brush configuration) */
	void BroadcastVisualState();

	// ============================================
	// Queries
	// ============================================

	/** Check if this slot is unoccupied/empty */
	UFUNCTION(BlueprintPure, Category = "GridSlot")
	bool IsUnoccupied() const { return SlotState == EInv_GridSlotState::Unoccupied; }

	/** Check if this slot is occupied */
	UFUNCTION(BlueprintPure, Category = "GridSlot")
	bool IsOccupied() const { return SlotState == EInv_GridSlotState::Occupied; }

	/** Check if this slot is selected/highlighted */
	UFUNCTION(BlueprintPure, Category = "GridSlot")
	bool IsSelected() const { return SlotState == EInv_GridSlotState::Selected; }

	/** Check if this slot can accept a placement (unoccupied or selected) */
	UFUNCTION(BlueprintPure, Category = "GridSlot")
	bool CanAcceptPlacement() const { return SlotState == EInv_GridSlotState::Unoccupied || SlotState == EInv_GridSlotState::Selected; }
};
