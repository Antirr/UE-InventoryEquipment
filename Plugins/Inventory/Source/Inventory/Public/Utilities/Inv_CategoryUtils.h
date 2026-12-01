#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "GameplayTagContainer.h"
#include "Inv_CategoryUtils.generated.h"

/**
 * Utility functions for working with GameplayTag-based item categories.
 */
UCLASS()
class INVENTORY_API UInv_CategoryUtils : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * Get the parent category tag from an item type tag.
	 * e.g., Inventory.Item.Weapon.Axe -> Inventory.Item.Weapon
	 * @param ItemTypeTag The specific item type tag
	 * @return The parent category tag
	 */
	UFUNCTION(BlueprintPure, Category = "Inventory|Category", meta = (DisplayName = "Get Category From Item Type"))
	static FGameplayTag GetCategoryFromItemType(const FGameplayTag& ItemTypeTag);

	/**
	 * Get display name for a category tag.
	 * @param CategoryTag The category GameplayTag
	 * @return Localized display name
	 */
	UFUNCTION(BlueprintPure, Category = "Inventory|Category", meta = (DisplayName = "Get Category Display Name"))
	static FText GetCategoryDisplayName(const FGameplayTag& CategoryTag);

	/**
	 * Check if a tag represents a category (immediate child of Inventory.Item).
	 * @param Tag The tag to check
	 * @return True if tag is Inventory.Item.Weapon, Inventory.Item.Armor, etc.
	 */
	UFUNCTION(BlueprintPure, Category = "Inventory|Category", meta = (DisplayName = "Is Category Tag"))
	static bool IsCategoryTag(const FGameplayTag& Tag);

	/**
	 * Check if an item type tag matches a category filter.
	 * e.g., Inventory.Item.Weapon.Axe matches Inventory.Item.Weapon
	 * @param ItemTypeTag The item's type tag
	 * @param CategoryTag The category filter to check against
	 * @return True if item matches the category
	 */
	UFUNCTION(BlueprintPure, Category = "Inventory|Category", meta = (DisplayName = "Item Matches Category"))
	static bool ItemMatchesCategory(const FGameplayTag& ItemTypeTag, const FGameplayTag& CategoryTag);
};
