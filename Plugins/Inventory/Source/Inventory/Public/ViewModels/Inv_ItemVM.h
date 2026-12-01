#pragma once

#include "CoreMinimal.h"
#include "ViewModels/Inv_ViewModelBase.h"
#include "Types/Inv_GridTypes.h"
#include "GameplayTagContainer.h"
#include "Styling/SlateBrush.h"
#include "Inv_ItemVM.generated.h"

class UInv_InventoryItem;
class UInv_FragmentVM;
class UInv_SetMembershipVM;
class UTexture2D;
struct FInv_ItemManifest;

/**
 * Represents a display-ready stat modifier for item descriptions.
 */
USTRUCT(BlueprintType)
struct INVENTORY_API FInv_StatModifierDisplay
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly)
	FText Label;

	UPROPERTY(BlueprintReadOnly)
	float Value = 0.f;

	UPROPERTY(BlueprintReadOnly)
	FGameplayTag ModifierTag;
};

/**
 * ViewModel representing a single inventory item.
 *
 * Design principle:
 * - Stored properties: Raw values from fragments needed for multiple getters
 * - FieldNotify getters: Derived/computed values for UI binding
 */
UCLASS(BlueprintType)
class INVENTORY_API UInv_ItemVM : public UInv_ViewModelBase
{
	GENERATED_BODY()

public:
	/** Initialize from an inventory item, extracting all fragment data */
	void InitializeFromItem(UInv_InventoryItem* InItem);

	/** Get the source inventory item */
	UFUNCTION(BlueprintPure, Category = "Item")
	UInv_InventoryItem* GetInventoryItem() const;

	/** Refresh data from the source item */
	UFUNCTION(BlueprintCallable, Category = "Item")
	void RefreshFromSource();

	// ============================================
	// Stored Data (raw values from fragments)
	// ============================================

	/** Item icon texture */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Item|Data")
	TObjectPtr<UTexture2D> Icon;

	/** Size of the item in grid cells */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Item|Data")
	FIntPoint GridSize = FIntPoint(1, 1);

	/** Padding around the item in grid */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Item|Data")
	float GridPadding = 0.f;

	/**
	 * Category tag for this item (e.g., Inventory.Item.Weapon).
	 * Used for filtering items into containers.
	 */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Item|Data")
	FGameplayTag CategoryTag;

	/** Item type gameplay tag (e.g., Inventory.Item.Weapon.Axe) */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Item|Data")
	FGameplayTag ItemType;

	/**
	 * Grid slot index where this item is displayed.
	 * Reads from/writes to InventoryItem.GridIndex (replicated).
	 * For multi-slot items, this is the upper-left origin slot.
	 */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Item|Position")
	int32 SlotIndex = INDEX_NONE;

	/** Whether this item can be stacked */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Item|Data")
	bool bIsStackable = false;

	/** Current stack count */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Item|Data")
	int32 StackCount = 1;

	/** Maximum stack size */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Item|Data")
	int32 MaxStackSize = 1;

	/** Whether this item is equipment */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Item|Data")
	bool bIsEquipment = false;

	/** Whether this item is currently equipped */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Item|Data")
	bool bIsEquipped = false;

	/** Whether this item is consumable */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Item|Data")
	bool bIsConsumable = false;

	/** Item weight */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Item|Data")
	float Weight = 0.f;

	/** Item rarity tag */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Item|Data")
	FGameplayTag RarityTag;

	/** Stat modifiers for this item */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Item|Data")
	TArray<FInv_StatModifierDisplay> StatModifiers;

	// ============================================
	// Fragment ViewModels (created by item fragments)
	// ============================================

	/**
	 * Array of fragment ViewModels for this item.
	 * Created by item fragments during InitializeFromItem.
	 * Used to populate ItemDescriptionWidget containers.
	 */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Item|Fragments")
	TArray<TObjectPtr<UInv_FragmentVM>> FragmentVMs;

	/**
	 * Get all fragment VMs that target a specific container tag.
	 * Used by ItemDescriptionWidget to populate containers.
	 */
	UFUNCTION(BlueprintPure, Category = "Item|Fragments")
	TArray<UInv_FragmentVM*> GetFragmentsForContainer(const FGameplayTag& ContainerTag) const;

	/**
	 * Get all fragment VMs of a specific type.
	 * @tparam T The fragment VM type to filter by
	 */
	template<typename T>
	TArray<T*> GetFragmentsOfType() const
	{
		TArray<T*> Result;
		for (UInv_FragmentVM* Fragment : FragmentVMs)
		{
			if (T* TypedFragment = Cast<T>(Fragment))
			{
				Result.Add(TypedFragment);
			}
		}
		return Result;
	}

	/**
	 * Find a fragment VM by type and tag.
	 * @tparam T The fragment VM type to find
	 * @param FragmentTag The tag to match
	 * @return The fragment VM, or nullptr if not found
	 */
	template<typename T>
	T* FindFragmentVM(const FGameplayTag& FragmentTag) const
	{
		for (UInv_FragmentVM* Fragment : FragmentVMs)
		{
			if (T* TypedFragment = Cast<T>(Fragment))
			{
				if (TypedFragment->FragmentTag.MatchesTagExact(FragmentTag))
				{
					return TypedFragment;
				}
			}
		}
		return nullptr;
	}

	/**
	 * Add a fragment ViewModel to this item.
	 * Called by item fragments during CreateFragmentVM.
	 */
	void AddFragmentVM(UInv_FragmentVM* FragmentVM);

	// ============================================
	// Set Membership
	// ============================================

	/**
	 * Set membership ViewModel if this item belongs to an equipment set.
	 * Cached reference for easy access.
	 */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Item|Set")
	TObjectPtr<UInv_SetMembershipVM> SetMembershipVM;

	/** Check if this item belongs to an equipment set */
	UFUNCTION(BlueprintPure, Category = "Item|Set")
	bool IsPartOfSet() const { return SetMembershipVM != nullptr; }

	// ============================================
	// Text Getters (FieldNotify - derived from stored data)
	// ============================================

	/** Get display name of the item */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "Item|Text")
	FText GetDisplayName() const;

	/** Get flavor/description text */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "Item|Text")
	FText GetFlavorText() const;

	/** Get formatted stack size text (e.g., "x5") - empty if not stackable or count is 1 */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "Item|Text")
	FText GetStackCountText() const;

	/** Get formatted stack info (e.g., "5/20") */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "Item|Text")
	FText GetStackInfoText() const;

	/** Get formatted weight text (e.g., "2.5 kg") */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "Item|Text")
	FText GetWeightText() const;

	// ============================================
	// Visual Getters (FieldNotify - derived from stored data)
	// ============================================

	/** Get icon dimensions for display */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "Item|Visual")
	FVector2D GetIconDimensions() const;

	/** Get a brush for the item icon */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "Item|Visual")
	FSlateBrush GetIconBrush() const;

	/** Get rarity display color */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "Item|Visual")
	FLinearColor GetRarityColor() const;

	/** Get a brush for the rarity indicator */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "Item|Visual")
	FSlateBrush GetRarityBrush() const;

	// ============================================
	// Visibility Getters (FieldNotify - derived from stored data)
	// ============================================

	/** Get visibility for stack count display - visible only if stackable and count > 1 */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "Item|Visibility")
	ESlateVisibility GetStackCountVisibility() const;

	/** Get visibility for rarity indicator */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "Item|Visibility")
	ESlateVisibility GetRarityVisibility() const;

	/** Get visibility for equipped indicator */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "Item|Visibility")
	ESlateVisibility GetEquippedIndicatorVisibility() const;

	/** Get visibility for consumable indicator */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "Item|Visibility")
	ESlateVisibility GetConsumableIndicatorVisibility() const;

	/** Get visibility for weight display */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "Item|Visibility")
	ESlateVisibility GetWeightVisibility() const;

	// ============================================
	// Position Management
	// ============================================

	/**
	 * Update the slot index and write back to the source InventoryItem.
	 * This updates InventoryItem.GridIndex which is replicated.
	 * @param NewIndex The new slot index (upper-left for multi-slot items)
	 */
	UFUNCTION(BlueprintCallable, Category = "Item|Position")
	void UpdateSlotIndex(int32 NewIndex);

	/**
	 * Compute grid position (row, col) from slot index.
	 * @param Columns Number of columns in the grid
	 * @return FIntPoint where X=column, Y=row
	 */
	UFUNCTION(BlueprintPure, Category = "Item|Position")
	FIntPoint GetGridPosition(int32 Columns) const;

private:
	/** Reference to the source inventory item */
	TWeakObjectPtr<UInv_InventoryItem> SourceItem;

	/** Extract data from all fragments */
	void ExtractFragmentData(const FInv_ItemManifest& Manifest);

	/** Create fragment ViewModels from all fragments */
	void CreateFragmentViewModels(const FInv_ItemManifest& Manifest);

	/** Broadcast all derived getter notifications */
	void BroadcastDerivedGetters();
};
