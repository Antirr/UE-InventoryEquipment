#pragma once

#include "NativeGameplayTags.h"

namespace Inventory::Item
{
	// ============================================
	// Root tag (parent of all item categories)
	// ============================================
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Root);

	// ============================================
	// Special slot tags
	// ============================================
	// Hotbar slots that accept any item (use with bDirectMatch = false)
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Hotbar);

	// ============================================
	// Category-level tags (used for container filtering)
	// ============================================
	// Access: Inventory::Item::Weapon, Inventory::Item::Armor, etc.
	// Tag string: "Inventory.Item.Weapon", "Inventory.Item.Armor", etc.
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Weapon);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Armor);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Consumable);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Resource);

	// ============================================
	// Item type tags (flat naming to avoid namespace conflicts)
	// ============================================
	// Access: Inventory::Item::Weapon_Axe, Inventory::Item::Armor_Head, etc.
	// Tag string: "Inventory.Item.Weapon.Axe", "Inventory.Item.Armor.Head", etc.

	// Weapons
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Weapon_Axe);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Weapon_Axe_BattleAxe);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Weapon_Axe_GreatAxe);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Weapon_Sword);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Weapon_Sword_LongSword);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Weapon_Sword_GreatSword);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Weapon_Katana);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Weapon_Katana_GreatKatana);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Weapon_Spear);

	// Armor
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Armor_Head);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Armor_Torso);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Armor_Hands);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Armor_Legs);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Armor_Feet);

	// Consumables
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Consumable_Potion_Small);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Consumable_Potion_Large);

	// Resources
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Resource_Seed);
}

// ============================================
// Effect Category Tags
// Used for grouping equipment effects into separate GameplayEffects
// ============================================
namespace Inventory::EffectCategory
{
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Weapon);     // MainHand, OffHand - weapon stats
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Armor);      // Head, Chest, Hands, Legs, Feet, Amulet
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(SetBonus);   // Set bonus effects (2/4, 4/4, etc.)
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Item);       // Passive effects from inventory/special slots
}

// ============================================
// Rarity Tags
// Used for item rarity display (colors) and attribute multipliers
// ============================================
namespace Inventory::Rarity
{
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Common);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Uncommon);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Rare);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Epic);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Legendary);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Mythic);
}
