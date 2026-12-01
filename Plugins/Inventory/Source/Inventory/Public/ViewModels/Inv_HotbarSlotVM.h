#pragma once

#include "CoreMinimal.h"
#include "ViewModels/Inv_ViewModelBase.h"
#include "Components/SlateWrapperTypes.h"
#include "Styling/SlateBrush.h"
#include "Inv_HotbarSlotVM.generated.h"

class UInv_ItemVM;
class UInv_HotbarVM;
class UInv_SelectionVM;
class UTexture2D;

/**
 * ViewModel for a single hotbar slot.
 * Contains display-ready data for the assigned item.
 * Binds to HotbarComponent slot data.
 */
UCLASS(BlueprintType)
class INVENTORY_API UInv_HotbarSlotVM : public UInv_ViewModelBase
{
	GENERATED_BODY()

public:
	// ============================================
	// Initialization
	// ============================================

	/**
	 * Initialize slot with index and owner.
	 * @param InSlotIndex The slot's index in the hotbar
	 * @param InOwner The owning HotbarVM
	 */
	void InitializeSlot(uint8 InSlotIndex, UInv_HotbarVM* InOwner);

	/**
	 * Update slot display data from item.
	 * @param InItemVM The item to display (may be nullptr for empty slot)
	 */
	void UpdateFromItem(UInv_ItemVM* InItemVM);

	/** Clear the slot (no item) */
	void ClearSlot();

	// ============================================
	// Slot Identity
	// ============================================

	/** Slot index (0-based) */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "HotbarSlot")
	uint8 SlotIndex = 0;

	/** Get display text for keybind (e.g., "1", "2", etc.) */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "HotbarSlot")
	FText GetKeybindText() const;

	// ============================================
	// Selection State
	// ============================================

	/** Whether this slot is currently selected */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "HotbarSlot|State")
	bool bIsSelected = false;

	/** Set selection state */
	void SetSelected(bool bSelected);

	// ============================================
	// Item Data
	// ============================================

	/** Reference to the assigned ItemVM (for detailed binding) */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "HotbarSlot|Item")
	TObjectPtr<UInv_ItemVM> ItemVM;

	/** Whether this slot is occupied */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "HotbarSlot|State")
	bool bIsOccupied = false;

	// ============================================
	// Visual Getters (FieldNotify - for UI binding)
	// ============================================

	/** Get the item icon */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "HotbarSlot|Visual")
	UTexture2D* GetIcon() const;

	/** Get icon brush */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "HotbarSlot|Visual")
	FSlateBrush GetIconBrush() const;

	/** Get stack count text (empty if not stackable or count is 1) */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "HotbarSlot|Visual")
	FText GetStackCountText() const;

	/** Get stack count visibility */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "HotbarSlot|Visual")
	ESlateVisibility GetStackCountVisibility() const;

	/** Get selection indicator visibility */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "HotbarSlot|Visual")
	ESlateVisibility GetSelectionVisibility() const;

	/** Get icon visibility (hidden when empty) */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "HotbarSlot|Visual")
	ESlateVisibility GetIconVisibility() const;

	// ============================================
	// Actions
	// ============================================

	/** Request to select this slot */
	UFUNCTION(BlueprintCallable, Category = "HotbarSlot|Actions")
	void RequestSelect();

	/** Request to use this slot's item */
	UFUNCTION(BlueprintCallable, Category = "HotbarSlot|Actions")
	void RequestUse();

	/** Request to clear this slot */
	UFUNCTION(BlueprintCallable, Category = "HotbarSlot|Actions")
	void RequestClear();

	// ============================================
	// SelectionVM Integration (for drag-drop in Inventory mode)
	// ============================================

	/**
	 * Handle click with SelectionVM awareness.
	 * When holding an item: assigns it to this slot.
	 * When not holding: picks up item from this slot (if occupied).
	 * @param SelectionVM The SelectionVM to interact with
	 * @param bReadOnly If true, no drag operations are allowed
	 * @return True if the click was handled
	 */
	UFUNCTION(BlueprintCallable, Category = "HotbarSlot|Selection")
	bool HandleClick(UInv_SelectionVM* SelectionVM, bool bReadOnly);

	/**
	 * Handle hover with SelectionVM awareness.
	 * When holding an item: shows drop preview.
	 * @param SelectionVM The SelectionVM to interact with
	 * @param bReadOnly If true, no drop preview is shown
	 */
	UFUNCTION(BlueprintCallable, Category = "HotbarSlot|Selection")
	void HandleHover(UInv_SelectionVM* SelectionVM, bool bReadOnly);

	/**
	 * Clear hover state.
	 */
	UFUNCTION(BlueprintCallable, Category = "HotbarSlot|Selection")
	void HandleUnhover();

	/**
	 * Check if this slot can accept the picked up item.
	 * @param SelectionVM The SelectionVM to check against
	 * @return True if the slot can accept the item
	 */
	UFUNCTION(BlueprintPure, Category = "HotbarSlot|Selection")
	bool CanAcceptPickedUpItem(UInv_SelectionVM* SelectionVM) const;

	// ============================================
	// Drop Preview State
	// ============================================

	/** Whether this slot is a valid drop target */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "HotbarSlot|State")
	bool bIsDropTarget = false;

	/** Whether this slot can accept the currently held item */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "HotbarSlot|State")
	bool bCanAcceptDrop = false;

	/** Get drop preview visibility */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "HotbarSlot|Visual")
	ESlateVisibility GetDropPreviewVisibility() const;

	// ============================================
	// Events
	// ============================================

	/** Called when slot content changes */
	DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnSlotContentChanged, UInv_HotbarSlotVM*, Slot, UInv_ItemVM*, NewItem);
	UPROPERTY(BlueprintAssignable, Category = "HotbarSlot|Events")
	FOnSlotContentChanged OnContentChanged;

private:
	/** Owning HotbarVM */
	TWeakObjectPtr<UInv_HotbarVM> OwningHotbar;

	/** Broadcast all visual property changes */
	void BroadcastVisualChanges();
};
