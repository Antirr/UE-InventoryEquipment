#pragma once

#include "CoreMinimal.h"
#include "ViewModels/Inv_ViewModelBase.h"
#include "GameplayTagContainer.h"
#include "Types/Inv_GridTypes.h"
#include "Inv_ItemContainerVM.generated.h"

class UInv_GridSlotVM;
class UInv_ItemVM;
class UInv_InventoryItem;

/**
 * ViewModel representing a container of inventory slots.
 * Used for category-based inventory tabs, chests, and any item container.
 *
 * Design principle:
 * - Container OWNS ItemVMs for items that belong to this category
 * - SlotVMs track their occupying item directly (OccupyingItem, OriginSlotIndex)
 * - ItemVM.SlotIndex is the authoritative source (synced with replicated InventoryItem.GridIndex)
 * - Container filters items by CategoryTag using GameplayTag matching
 *
 * Occupancy:
 * - Each slot knows its OccupyingItem via GridSlotVM.OccupyingItem
 * - OccupiedSlotIndices: TSet for O(1) count and iteration
 * - RecomputeOccupancy() sets OccupyingItem on each slot from ItemVM.SlotIndex
 */
UCLASS(BlueprintType)
class INVENTORY_API UInv_ItemContainerVM : public UInv_ViewModelBase
{
	GENERATED_BODY()

public:
	virtual void Deinitialize() override;
	/**
	 * Initialize the container with a specified number of slots.
	 * Widget decides how many slots based on its layout configuration.
	 * @param InSlotCount Number of slots to create
	 */
	UFUNCTION(BlueprintCallable, Category = "Container")
	void InitializeSlots(int32 InSlotCount);

	/**
	 * Expand the container by adding more slots.
	 * Used for dynamic slot expansion when running low on empty slots.
	 * @param NewSlotCount Total slot count after expansion
	 */
	UFUNCTION(BlueprintCallable, Category = "Container")
	void ExpandSlots(int32 NewSlotCount);

	// ============================================
	// Container Properties (FieldNotify for binding)
	// ============================================

	/**
	 * Category tag for filtering items into this container.
	 * e.g., Inventory.Item.Weapon filters weapons.
	 * Empty tag = show all items (for generic containers like chests).
	 */
	UPROPERTY(BlueprintReadWrite, FieldNotify, Category = "Container")
	FGameplayTag CategoryTag;

	/**
	 * Layout mode determines how items are positioned in the grid.
	 * UseStoredPositions: Use ItemVM.SlotIndex from InventoryItem.GridIndex
	 * AutoFlow: Ignore stored positions, auto-layout by sort order
	 */
	UPROPERTY(BlueprintReadWrite, FieldNotify, Category = "Container|Layout")
	EInv_LayoutMode LayoutMode = EInv_LayoutMode::UseStoredPositions;

	/** Number of columns in the grid (set by widget) */
	UPROPERTY(BlueprintReadWrite, Category = "Container|Layout")
	int32 GridColumns = 10;

	/** Array of slot ViewModels (purely visual state) */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Container")
	TArray<TObjectPtr<UInv_GridSlotVM>> Slots;

	/** Array of ItemVMs owned by this container */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Container")
	TArray<TObjectPtr<UInv_ItemVM>> Items;

	// ============================================
	// FieldNotify Getters
	// ============================================

	/** Get total number of slots */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "Container|Stats")
	int32 GetSlotCount() const;

	/** Get number of occupied slots */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "Container|Stats")
	int32 GetOccupiedSlotCount() const;

	/** Get number of empty slots */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "Container|Stats")
	int32 GetEmptySlotCount() const;

	/** Check if the container has any items */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "Container|Stats")
	bool HasItems() const;

	// ============================================
	// Slot Access
	// ============================================

	/** Get slot at a specific index */
	UFUNCTION(BlueprintPure, Category = "Container|Query")
	UInv_GridSlotVM* GetSlotAt(int32 Index) const;

	/** Find first available empty slot index (-1 if none) */
	UFUNCTION(BlueprintPure, Category = "Container|Query")
	int32 FindFirstAvailableSlot() const;

	/** Find first available slot that can fit an item of given size */
	UFUNCTION(BlueprintPure, Category = "Container|Query")
	int32 FindFirstAvailableSlotForSize(const FIntPoint& ItemSize) const;

	// ============================================
	// Occupancy (slot's OccupyingItem is source of truth)
	// ============================================

	/**
	 * Check if a slot is occupied by a visible item.
	 * Checks the slot's OccupyingItem directly - filtered items have no OccupyingItem
	 * and are therefore considered unoccupied (slots are available for placement).
	 */
	UFUNCTION(BlueprintPure, Category = "Container|Occupancy")
	bool IsSlotOccupied(int32 SlotIndex) const;

	/**
	 * Get the ItemVM at a specific slot.
	 * Works for both origin and secondary slots of multi-slot items.
	 */
	UFUNCTION(BlueprintPure, Category = "Container|Occupancy")
	UInv_ItemVM* GetItemAtSlot(int32 SlotIndex) const;

	/**
	 * Get the origin slot index for a given slot.
	 * For multi-slot items, any cell returns the upper-left origin.
	 * Returns INDEX_NONE if slot is empty.
	 */
	UFUNCTION(BlueprintPure, Category = "Container|Occupancy")
	int32 GetOriginSlotForIndex(int32 SlotIndex) const;

	/**
	 * Check if a slot is the origin of a multi-slot item.
	 * Returns true if this is the upper-left cell of an item.
	 */
	UFUNCTION(BlueprintPure, Category = "Container|Occupancy")
	bool IsOriginSlot(int32 SlotIndex) const;

	/**
	 * Recompute the occupancy cache from ItemVM.SlotIndex values.
	 * Called after layout changes, item additions/removals.
	 */
	UFUNCTION(BlueprintCallable, Category = "Container|Occupancy")
	void RecomputeOccupancy();

	/**
	 * Highlight or unhighlight all slots occupied by an item.
	 * Used when hovering any cell of a multi-slot item to highlight all its cells.
	 * @param OriginSlotIndex The origin (upper-left) slot of the item
	 * @param bHighlight True to set Selected state, false to restore to Occupied
	 */
	void HighlightItemSlots(int32 OriginSlotIndex, bool bHighlight);

	/**
	 * Clear the visual state and occupancy of slots when an item is picked up.
	 * Clears OccupyingItem reference and sets slots to Unoccupied state.
	 * @param OriginSlotIndex The origin slot of the item being picked up
	 * @param ItemSize The grid size of the item
	 */
	void ClearItemSlotVisuals(int32 OriginSlotIndex, const FIntPoint& ItemSize);

	// ============================================
	// Item Placement
	// ============================================

	/**
	 * Add an item to this container at a specific slot.
	 * Updates ItemVM.SlotIndex and recomputes occupancy.
	 * @param Item The ItemVM to place
	 * @param SlotIndex Linear index of the origin slot
	 * @return True if placement succeeded
	 */
	UFUNCTION(BlueprintCallable, Category = "Container|Placement")
	bool AddItem(UInv_ItemVM* Item, int32 SlotIndex);

	/**
	 * Remove an item from this container.
	 * Removes from Items array and recomputes occupancy.
	 * @param Item The ItemVM to remove
	 */
	UFUNCTION(BlueprintCallable, Category = "Container|Placement")
	void RemoveItem(UInv_ItemVM* Item);

	/**
	 * Move an item to a new slot position.
	 * Updates ItemVM.SlotIndex and recomputes occupancy.
	 * @param Item The ItemVM to move
	 * @param NewSlotIndex The new origin slot index
	 * @return True if move succeeded
	 */
	UFUNCTION(BlueprintCallable, Category = "Container|Placement")
	bool MoveItem(UInv_ItemVM* Item, int32 NewSlotIndex);

	/**
	 * Clear all items from the container.
	 */
	UFUNCTION(BlueprintCallable, Category = "Container|Placement")
	void ClearAllItems();

	// ============================================
	// Item Queries
	// ============================================

	/** Get all items in this container */
	UFUNCTION(BlueprintPure, Category = "Container|Query")
	TArray<UInv_ItemVM*> GetAllItems() const;

	/** Get item count */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "Container|Query")
	int32 GetItemCount() const;

	/** Check if a specific item is in this container */
	UFUNCTION(BlueprintPure, Category = "Container|Query")
	bool ContainsItem(UInv_ItemVM* Item) const;

	/** Get the first item in the container (for auto-selection) */
	UFUNCTION(BlueprintPure, Category = "Container|Query")
	UInv_ItemVM* GetFirstItem() const;

	// ============================================
	// Category Filtering
	// ============================================

	/**
	 * Check if an item belongs in this container based on its CategoryTag.
	 * Uses FGameplayTag::MatchesTag() for hierarchical matching.
	 * @param ItemCategoryTag The item's category tag
	 * @return True if the item matches this container's filter
	 */
	UFUNCTION(BlueprintPure, Category = "Container|Filtering")
	bool AcceptsItemWithTag(const FGameplayTag& ItemCategoryTag) const;

	// ============================================
	// Display Layer (Filter/Sort - Visual Only)
	// ============================================
	// These affect visual ordering only - does NOT mutate actual slot positions.

	/** Filtered and sorted indices into Slots array */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Container|Display")
	TArray<int32> DisplayIndices;

	/** Active category filter for display (empty = show all) */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Container|Display")
	FGameplayTag DisplayCategoryFilter;

	/** Active search filter for display (empty = show all) */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Container|Display")
	FString SearchFilter;

	/** Current sort mode */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Container|Display")
	EInv_SortMode SortMode = EInv_SortMode::Default;

	/** Sort direction (true = ascending, false = descending) */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Container|Display")
	bool bSortAscending = true;

	/**
	 * Set the category filter for display.
	 * Rebuilds DisplayIndices to only show items matching the filter.
	 * @param InCategoryTag Category to filter by (empty = show all)
	 */
	UFUNCTION(BlueprintCallable, Category = "Container|Display")
	void SetCategoryFilter(const FGameplayTag& InCategoryTag);

	/**
	 * Set the search filter for display.
	 * Filters items whose display name contains the search text.
	 * @param InSearchText Text to search for (empty = show all)
	 */
	UFUNCTION(BlueprintCallable, Category = "Container|Display")
	void SetSearchFilter(const FString& InSearchText);

	/**
	 * Set the sort mode for display.
	 * @param Mode Sort mode to use
	 * @param bAscending Sort direction
	 */
	UFUNCTION(BlueprintCallable, Category = "Container|Display")
	void SetSortMode(EInv_SortMode Mode, bool bAscending = true);

	/** Clear all display filters (shows all items) */
	UFUNCTION(BlueprintCallable, Category = "Container|Display")
	void ClearFilters();

	/** Get slots in display order (filtered/sorted view) */
	UFUNCTION(BlueprintPure, Category = "Container|Display")
	TArray<UInv_GridSlotVM*> GetDisplaySlots() const;

	/** Get items in display order (filtered/sorted view) */
	UFUNCTION(BlueprintPure, Category = "Container|Display")
	TArray<UInv_ItemVM*> GetDisplayItems() const;

	/** Check if an item passes the current display filters (category + search) */
	UFUNCTION(BlueprintPure, Category = "Container|Display")
	bool PassesDisplayFilters(UInv_ItemVM* Item) const;

	// ============================================
	// ItemVM Lifecycle (Container owns ItemVMs)
	// ============================================

	/**
	 * Create an ItemVM for an inventory item and add it to this container.
	 * @param Item The source inventory item
	 * @param SlotIndex Slot to place the item in (-1 for auto-placement)
	 * @return The created ItemVM, or nullptr if failed
	 */
	UInv_ItemVM* CreateAndAddItem(UInv_InventoryItem* Item, int32 SlotIndex = INDEX_NONE);

	/**
	 * Remove an ItemVM from this container and clean it up.
	 * @param Item The inventory item to remove
	 */
	void RemoveAndDestroyItem(UInv_InventoryItem* Item);

	/**
	 * Find the ItemVM for a given inventory item.
	 * @param Item The source inventory item
	 * @return The ItemVM, or nullptr if not found
	 */
	UFUNCTION(BlueprintPure, Category = "Container|Query")
	UInv_ItemVM* FindItemVM(UInv_InventoryItem* Item) const;

	/**
	 * Refresh an ItemVM when its source item changes (stack count, etc.)
	 * @param Item The inventory item that changed
	 */
	void RefreshItem(UInv_InventoryItem* Item);

private:
	/** Map from inventory items to their ViewModels for fast lookup */
	UPROPERTY(Transient)
	TMap<TWeakObjectPtr<UInv_InventoryItem>, TObjectPtr<UInv_ItemVM>> ItemToViewModelMap;

	// ============================================
	// Occupancy Count Cache (optimization for GetOccupiedSlotCount)
	// ============================================

	/** Set of occupied slot indices - used only for O(1) count, NOT for occupancy checks.
	 *  The slot's OccupyingItem is the source of truth for IsSlotOccupied(). */
	TSet<int32> OccupiedSlotIndices;

	// ============================================
	// Helpers
	// ============================================

	/** Get linear slot indices for a multi-slot item given origin and size */
	TArray<int32> GetSlotIndicesForItem(int32 OriginIndex, const FIntPoint& ItemSize) const;

	/** Check if all required slots are available for placement */
	bool AreSlotsAvailable(const TArray<int32>& SlotIndices) const;

	/** Check if slots are available, ignoring a specific item (for move operations) */
	bool AreSlotsAvailableExcluding(const TArray<int32>& SlotIndices, UInv_ItemVM* ExcludeItem) const;

	// ============================================
	// Display Layer Helpers
	// ============================================

	/** Rebuild DisplayIndices based on current filters and sort */
	void RebuildDisplayIndices();

	/** Sort DisplayIndices based on current SortMode */
	void SortDisplayIndices();
};
