

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Items/Manifest/Inv_ItemManifest.h"
#include "Types/Inv_GridTypes.h"

#include "Inv_InventoryItem.generated.h"

class UInv_ItemVM;
class UInv_DynamicFragment;

/**
 * Represents an item in the inventory with its manifest data and grid position.
 * Grid position is tracked for save/load persistence.
 */
UCLASS()
class INVENTORY_API UInv_InventoryItem : public UObject
{
	GENERATED_BODY()

public:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual bool IsSupportedForNetworking() const override { return true; }

	void SetItemManifest(const FInv_ItemManifest& Manifest);

	/** Get the item manifest. Returns empty manifest if not initialized. */
	const FInv_ItemManifest& GetItemManifest() const;

	/** Get mutable item manifest. Returns empty manifest if not initialized. */
	FInv_ItemManifest& GetItemManifestMutable();

	/** Check if this item has a valid manifest */
	bool HasValidManifest() const { return ItemManifest.IsValid(); }
	bool IsStackable() const;
	bool IsConsumable() const;
	int32 GetTotalStackSize() const { return TotalStackCount; }
	void SetTotalStackSize(int32 StackSize) { TotalStackCount = StackSize; }

	// ============================================
	// Grid Position (for save/load persistence)
	// ============================================

	/** Get the grid index where this item is placed (upper-left for multi-slot items) */
	UFUNCTION(BlueprintCallable, Category = "Inventory|Grid")
	int32 GetGridIndex() const { return GridIndex; }

	/** Set the grid index where this item is placed */
	UFUNCTION(BlueprintCallable, Category = "Inventory|Grid")
	void SetGridIndex(int32 InGridIndex) { GridIndex = InGridIndex; }

	/** Get the category tag of grid this item is in */
	UFUNCTION(BlueprintCallable, Category = "Inventory|Grid")
	FGameplayTag GetGridCategory() const { return GridCategory; }

	/** Set the category tag of grid this item is in */
	UFUNCTION(BlueprintCallable, Category = "Inventory|Grid")
	void SetGridCategory(const FGameplayTag& InCategory) { GridCategory = InCategory; }

	/** Check if this item has a valid grid position */
	UFUNCTION(BlueprintCallable, Category = "Inventory|Grid")
	bool HasValidGridPosition() const { return GridIndex != INDEX_NONE && GridCategory.IsValid(); }

	/** Clear the grid position (when item is picked up/removed from grid) */
	UFUNCTION(BlueprintCallable, Category = "Inventory|Grid")
	void ClearGridPosition() { GridIndex = INDEX_NONE; }

	// ============================================
	// ViewModel (CLIENT-SIDE ONLY)
	// ============================================

	/** Get cached ItemVM (may be null if not yet created on this client) */
	UFUNCTION(BlueprintPure, Category = "Inventory|ViewModel")
	UInv_ItemVM* GetItemVM() const { return CachedItemVM; }

	/**
	 * Get or create the ItemVM for this item.
	 * Called by CLIENT when item is added/replicated.
	 * Creates ItemVM, Assimilates manifest to create FragmentVMs, caches and returns.
	 * @param Outer The outer object to own the created ItemVM (typically InventoryVM)
	 */
	UFUNCTION(BlueprintCallable, Category = "Inventory|ViewModel")
	UInv_ItemVM* GetOrCreateViewModel(UObject* Outer);

	// ============================================
	// Dynamic Fragments
	// ============================================

	/** Get all dynamic fragments */
	const TArray<TObjectPtr<UInv_DynamicFragment>>& GetDynamicFragments() const { return DynamicFragments; }

	/** Add a dynamic fragment to this item */
	void AddDynamicFragment(UInv_DynamicFragment* Fragment);

	/**
	 * Copy runtime state from another item's dynamic fragments.
	 * Used when splitting stacks to preserve timer/durability state.
	 * Matches fragments by class type.
	 * @param SourceItem The item to copy dynamic fragment state from
	 */
	void CopyDynamicFragmentStateFrom(const UInv_InventoryItem* SourceItem);

private:
	UPROPERTY(Replicated, VisibleAnywhere, meta = (BaseStruct = "/Script/Inventory.Inv_ItemManifest"), Category = "Inventory")
	FInstancedStruct ItemManifest;

	UPROPERTY(Replicated)
	int32 TotalStackCount {0};

	/** Grid index where this item is placed (saved for persistence) */
	UPROPERTY(Replicated, SaveGame)
	int32 GridIndex {INDEX_NONE};

	/** Category tag of grid this item is in (saved for persistence) */
	UPROPERTY(Replicated, SaveGame)
	FGameplayTag GridCategory;

	/** Cached reference to this item's ViewModel (CLIENT-SIDE ONLY, Transient - not replicated) */
	UPROPERTY(Transient)
	TObjectPtr<UInv_ItemVM> CachedItemVM;

	/** Dynamic fragments that mutate at runtime (timers, durability, etc.) */
	UPROPERTY(Replicated)
	TArray<TObjectPtr<UInv_DynamicFragment>> DynamicFragments;
};

/** Get a fragment by type from an inventory item (no tag matching required) */
template <typename FragmentType>
const FragmentType* GetFragment(const UInv_InventoryItem* Item)
{
	if (!IsValid(Item)) return nullptr;
	const FInv_ItemManifest& Manifest = Item->GetItemManifest();
	return Manifest.GetFragmentOfType<FragmentType>();
}

/** Get a fragment by type and tag from an inventory item */
template <typename FragmentType>
const FragmentType* GetFragmentWithTag(const UInv_InventoryItem* Item, const FGameplayTag& Tag)
{
	if (!IsValid(Item)) return nullptr;
	const FInv_ItemManifest& Manifest = Item->GetItemManifest();
	return Manifest.GetFragmentOfTypeWithTag<FragmentType>(Tag);
}

/** Get a dynamic fragment by type from an inventory item */
template <typename DynamicFragmentType>
DynamicFragmentType* GetDynamicFragment(const UInv_InventoryItem* Item)
{
	if (!IsValid(Item)) return nullptr;
	for (const TObjectPtr<UInv_DynamicFragment>& Fragment : Item->GetDynamicFragments())
	{
		if (DynamicFragmentType* TypedFragment = Cast<DynamicFragmentType>(Fragment))
		{
			return TypedFragment;
		}
	}
	return nullptr;
}
