#pragma once

#include "CoreMinimal.h"
#include "Widgets/Inventory/Slots/Inv_Slot.h"
#include "Inv_InteractiveSlot.generated.h"

class UInv_GridSlotVM;
class UInv_SelectionVM;
class UInv_ItemVM;
class UInv_SlottedItem;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnInteractiveSlotFocusEvent, int32, GridIndex);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnInteractiveSlotContextAction, int32, GridIndex, UInv_ItemVM*, ItemVM);

/**
 * Interactive slot for inventory with placement logic.
 * Adds CanPlace, swap, and stack logic to base slot.
 *
 * NO tag filtering for efficiency (hundreds of slots).
 * For tag-filtered slots, use UInv_EquipSlot.
 *
 * Placement Flow:
 * 1. Click with held item -> CanPlace() check
 * 2. If empty: place item
 * 3. If occupied with different item: swap
 * 4. If occupied with same stackable: stack (overflow becomes held item)
 */
UCLASS()
class INVENTORY_API UInv_InteractiveSlot : public UInv_Slot
{
	GENERATED_BODY()

public:
	// ============================================
	// Grid Position
	// ============================================

	int32 GetTileIndex() const { return TileIndex; }
	void SetTileIndex(int32 Index) { TileIndex = Index; }

	// ============================================
	// CanPlace Interface
	// ============================================

	/**
	 * Check if an item can be placed in this slot.
	 * Base implementation always returns true.
	 * Override in subclasses for tag filtering, etc.
	 * @param ItemVM The item to check
	 * @return True if item can be placed
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "InteractiveSlot|Placement")
	bool CanPlace(UInv_ItemVM* ItemVM) const;
	virtual bool CanPlace_Implementation(UInv_ItemVM* ItemVM) const;

	/**
	 * Attempt to place an item in this slot.
	 * Handles empty, swap, and stack cases.
	 * Routes through SelectionVM for proper state management.
	 * @param ItemVM The item to place
	 * @return True if placement was handled
	 */
	UFUNCTION(BlueprintCallable, Category = "InteractiveSlot|Placement")
	virtual bool TryPlace(UInv_ItemVM* ItemVM);

	// ============================================
	// ViewModel Binding (Blueprint sets the actual VM)
	// ============================================

	/**
	 * Set the ViewModel for this slot.
	 * Called by Blueprint to establish the binding.
	 * The ViewModel is stored in Blueprint, not C++.
	 */
	UFUNCTION(BlueprintCallable, Category = "InteractiveSlot")
	void SetViewModel(UInv_GridSlotVM* InViewModel);

	/** Called when a GridSlotViewModel is assigned. Override in Blueprint to set up bindings. */
	UFUNCTION(BlueprintImplementableEvent, Category = "InteractiveSlot")
	void OnViewModelSet(UInv_GridSlotVM* InViewModel);

	// ============================================
	// SlottedItem Management
	// ============================================

	/** Get the SlottedItem widget in this slot */
	UFUNCTION(BlueprintPure, Category = "InteractiveSlot")
	UInv_SlottedItem* GetSlottedItem() const { return SlottedItemWidget; }

	/** Set the SlottedItem widget */
	UFUNCTION(BlueprintCallable, Category = "InteractiveSlot")
	virtual void SetSlottedItem(UInv_SlottedItem* InSlottedItem);

	/** Clear the SlottedItem widget */
	UFUNCTION(BlueprintCallable, Category = "InteractiveSlot")
	void ClearSlottedItem();

	// ============================================
	// State Query
	// ============================================

	/** Check if slot is occupied */
	UFUNCTION(BlueprintPure, Category = "InteractiveSlot")
	bool IsOccupied() const { return SlottedItemWidget != nullptr; }

	/** Get the ItemVM in this slot (if any) */
	UFUNCTION(BlueprintPure, Category = "InteractiveSlot")
	UInv_ItemVM* GetItemVM() const;

	// ============================================
	// Events
	// ============================================

	/** Broadcast when slot is clicked (mouse click or gamepad confirm) */
	UPROPERTY(BlueprintAssignable, Category = "InteractiveSlot|Events")
	FOnInteractiveSlotFocusEvent OnSlotClicked;

	/** Broadcast when slot gains focus (hover or keyboard navigation) */
	UPROPERTY(BlueprintAssignable, Category = "InteractiveSlot|Events")
	FOnInteractiveSlotFocusEvent OnSlotFocused;

	/** Broadcast when slot loses focus */
	UPROPERTY(BlueprintAssignable, Category = "InteractiveSlot|Events")
	FOnInteractiveSlotFocusEvent OnSlotUnfocused;

	/** Broadcast when context action (right-click) is triggered on this slot */
	UPROPERTY(BlueprintAssignable, Category = "InteractiveSlot|Events")
	FOnInteractiveSlotContextAction OnContextAction;

protected:
	// ============================================
	// Lifecycle
	// ============================================

	virtual void NativeOnInitialized() override;

	// ============================================
	// UInv_FocusableWidget Overrides
	// ============================================

	virtual void HandleClicked() override;
	virtual void HandleHovered() override;
	virtual void HandleUnhovered() override;
	virtual void HandleFocused() override;
	virtual void HandleUnfocused() override;
	virtual void HandleContextAction() override;

	// ============================================
	// Brushes (configured in widget, copied to VM)
	// ============================================

	UPROPERTY(EditAnywhere, Category = "InteractiveSlot|Appearance")
	FSlateBrush Brush_Unoccupied;

	UPROPERTY(EditAnywhere, Category = "InteractiveSlot|Appearance")
	FSlateBrush Brush_Occupied;

	UPROPERTY(EditAnywhere, Category = "InteractiveSlot|Appearance")
	FSlateBrush Brush_Selected;

	UPROPERTY(EditAnywhere, Category = "InteractiveSlot|Appearance")
	FSlateBrush Brush_Invalid;

	/** Get the SelectionVM from UIManagerSubsystem */
	UInv_SelectionVM* GetSelectionVM();

private:
	/** Slot index in the grid */
	int32 TileIndex = INDEX_NONE;

	/** SlottedItem widget in this slot (set via Blueprint or SetSlottedItem) */
	UPROPERTY()
	TObjectPtr<UInv_SlottedItem> SlottedItemWidget;
};
