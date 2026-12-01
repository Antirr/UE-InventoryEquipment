#pragma once

#include "CoreMinimal.h"
#include "ViewModels/Inv_ViewModelBase.h"
#include "GameplayTagContainer.h"
#include "Inv_InventoryVM.generated.h"

class UInv_InventoryComponent;
class UInv_ItemVM;
class UInv_InventoryItem;
class UInv_ItemContainerVM;
struct FInv_SlotAvailabilityResult;

/**
 * ViewModel representing the entire inventory state.
 * Uses a SINGLE ItemContainerVM with category filtering (not multiple containers).
 *
 * Design:
 * - OWNS a single ItemContainerVM
 * - Receives pre-created ItemVMs from InventoryComponent
 * - Places ItemVMs in available slots
 * - Category filtering is done via ItemContainerVM.SetCategoryFilter()
 *
 * Usage:
 * - Call InitializeWithComponent() then InitializeContainer()
 * - InventoryComponent creates ItemVMs and passes via AddItemVM()
 * - Widgets bind to the single ItemContainer
 */
UCLASS(BlueprintType)
class INVENTORY_API UInv_InventoryVM : public UInv_ViewModelBase
{
	GENERATED_BODY()

public:
	/** Initialize with an inventory component */
	void InitializeWithComponent(UInv_InventoryComponent* InInventoryComponent);

	/**
	 * Initialize the single item container with grid dimensions.
	 * Call this after InitializeWithComponent.
	 * @param Rows Number of rows in the grid
	 * @param Columns Number of columns in the grid
	 */
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void InitializeContainer(int32 Rows, int32 Columns);

	virtual void Deinitialize() override;

	// ============================================
	// Container Access
	// ============================================

	/** Get the single item container */
	UFUNCTION(BlueprintPure, Category = "Inventory|Container")
	UInv_ItemContainerVM* GetItemContainer() const { return ItemContainer; }

	// ============================================
	// ItemVM Management (called by InventoryComponent)
	// ============================================

	/**
	 * Add an already-created ItemVM to the inventory.
	 * Called by InventoryComponent after creating the VM.
	 * Places the ItemVM in an available slot.
	 * @param ItemVM The ItemVM to add (must not be null)
	 */
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void AddItemVM(UInv_ItemVM* ItemVM);

	/**
	 * Remove an ItemVM from the inventory.
	 * Called when item is removed from InventoryList.
	 * @param ItemVM The ItemVM to remove
	 */
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void RemoveItemVM(UInv_ItemVM* ItemVM);

	// ============================================
	// FieldNotify Getters
	// ============================================

	/** Get total item count */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "Inventory|Stats")
	int32 GetTotalItemCount() const;

	/** Check if inventory is empty */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "Inventory|Stats")
	bool IsEmpty() const;

	// ============================================
	// Item Queries
	// ============================================

	/**
	 * Get items matching a category tag.
	 * @param CategoryTag e.g., Inventory.Item.Weapon matches all weapons
	 * @return Array of ItemVMs matching the category
	 */
	UFUNCTION(BlueprintPure, Category = "Inventory|Query")
	TArray<UInv_ItemVM*> GetItemsMatchingCategory(const FGameplayTag& CategoryTag) const;

	/** Find ViewModel for an inventory item */
	UFUNCTION(BlueprintPure, Category = "Inventory|Query")
	UInv_ItemVM* FindViewModelForItem(UInv_InventoryItem* Item) const;

	/** Get the inventory component */
	UFUNCTION(BlueprintPure, Category = "Inventory|Query")
	UInv_InventoryComponent* GetInventoryComponent() const;

private:
	/** Reference to the inventory component */
	TWeakObjectPtr<UInv_InventoryComponent> InventoryComponent;

	/** Single container for all items (filtered by category as needed) */
	UPROPERTY(Transient)
	TObjectPtr<UInv_ItemContainerVM> ItemContainer;

	// ============================================
	// Delegate Handlers (for updating existing ItemVMs)
	// ============================================

	UFUNCTION()
	void OnStackChanged(const FInv_SlotAvailabilityResult& Result);

	/** Bind to inventory component delegates */
	void BindToComponent();

	/** Unbind from inventory component delegates */
	void UnbindFromComponent();
};
