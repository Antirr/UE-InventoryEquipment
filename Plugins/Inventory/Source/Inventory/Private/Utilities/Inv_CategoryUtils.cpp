#include "Utilities/Inv_CategoryUtils.h"
#include "Items/Inv_ItemTags.h"

FGameplayTag UInv_CategoryUtils::GetCategoryFromItemType(const FGameplayTag& ItemTypeTag)
{
	if (!ItemTypeTag.IsValid())
	{
		return FGameplayTag();
	}

	// Check if the tag itself is already a category (direct child of Inventory.Item)
	// e.g., Inventory.Item.Consumable IS a category
	if (IsCategoryTag(ItemTypeTag))
	{
		return ItemTypeTag;
	}

	// Get the parent tag at depth 3 (Inventory.Item.Category)
	// e.g., Inventory.Item.Weapon.Sword -> Inventory.Item.Weapon
	FGameplayTag ParentTag = ItemTypeTag.RequestDirectParent();

	// Keep going up until we're at the category level (child of Inventory.Item)
	while (ParentTag.IsValid())
	{
		FGameplayTag GrandParent = ParentTag.RequestDirectParent();
		if (GrandParent.MatchesTagExact(Inventory::Item::Root))
		{
			// ParentTag is now at Inventory.Item.{Category} level
			return ParentTag;
		}
		ParentTag = GrandParent;
	}

	// If we couldn't find a valid category parent, return empty
	return FGameplayTag();
}

FText UInv_CategoryUtils::GetCategoryDisplayName(const FGameplayTag& CategoryTag)
{
	if (!CategoryTag.IsValid())
	{
		return NSLOCTEXT("Inventory", "Category_None", "All Items");
	}

	if (CategoryTag.MatchesTagExact(Inventory::Item::Weapon))
	{
		return NSLOCTEXT("Inventory", "Category_Weapon", "Weapons");
	}
	if (CategoryTag.MatchesTagExact(Inventory::Item::Armor))
	{
		return NSLOCTEXT("Inventory", "Category_Armor", "Armor");
	}
	if (CategoryTag.MatchesTagExact(Inventory::Item::Consumable))
	{
		return NSLOCTEXT("Inventory", "Category_Consumable", "Consumables");
	}
	if (CategoryTag.MatchesTagExact(Inventory::Item::Resource))
	{
		return NSLOCTEXT("Inventory", "Category_Resource", "Resources");
	}

	// For unknown tags, use the tag name
	return FText::FromString(CategoryTag.ToString());
}

bool UInv_CategoryUtils::IsCategoryTag(const FGameplayTag& Tag)
{
	if (!Tag.IsValid())
	{
		return false;
	}

	// A category tag is an immediate child of Inventory.Item
	FGameplayTag Parent = Tag.RequestDirectParent();
	return Parent.IsValid() && Parent.MatchesTagExact(Inventory::Item::Root);
}

bool UInv_CategoryUtils::ItemMatchesCategory(const FGameplayTag& ItemTypeTag, const FGameplayTag& CategoryTag)
{
	if (!ItemTypeTag.IsValid())
	{
		return false;
	}

	// Empty category means match all
	if (!CategoryTag.IsValid())
	{
		return true;
	}

	// Use hierarchical tag matching
	return ItemTypeTag.MatchesTag(CategoryTag);
}
