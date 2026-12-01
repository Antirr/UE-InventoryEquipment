#include "Items/Inv_ItemTags.h"

namespace Inventory::Item
{
	// ============================================
	// Root tag (parent of all item categories)
	// ============================================
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Root, "Inventory.Item", "Root tag for all inventory items");

	// ============================================
	// Special slot tags
	// ============================================
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Hotbar, "Inventory.Item.Hotbar", "Hotbar slot - accepts any item when used with bDirectMatch = false");

	// ============================================
	// Category-level tags
	// ============================================
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Weapon, "Inventory.Item.Weapon", "Weapon category");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Armor, "Inventory.Item.Armor", "Armor category");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Consumable, "Inventory.Item.Consumable", "Consumable category");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Resource, "Inventory.Item.Resource", "Resource category");

	// ============================================
	// Item type tags (flat naming, hierarchical tag strings)
	// ============================================

	// Weapons
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Weapon_Axe, "Inventory.Item.Weapon.Axe", "Axe");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Weapon_Axe_BattleAxe, "Inventory.Item.Weapon.Axe.BattleAxe", "Battle Axe");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Weapon_Axe_GreatAxe, "Inventory.Item.Weapon.Axe.GreatAxe", "Great Axe");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Weapon_Sword, "Inventory.Item.Weapon.Sword", "Sword");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Weapon_Sword_LongSword, "Inventory.Item.Weapon.Sword.LongSword", "Long Sword");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Weapon_Sword_GreatSword, "Inventory.Item.Weapon.Sword.GreatSword", "Great Sword");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Weapon_Katana, "Inventory.Item.Weapon.Katana", "Katana");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Weapon_Katana_GreatKatana, "Inventory.Item.Weapon.Katana.GreatKatana", "Great Katana");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Weapon_Spear, "Inventory.Item.Weapon.Spear", "Spear");

	// Armor
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Armor_Head, "Inventory.Item.Armor.Head", "Head armor");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Armor_Torso, "Inventory.Item.Armor.Torso", "Torso armor");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Armor_Hands, "Inventory.Item.Armor.Hands", "Hand armor");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Armor_Legs, "Inventory.Item.Armor.Legs", "Leg armor");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Armor_Feet, "Inventory.Item.Armor.Feet", "Foot armor");

	// Consumables
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Consumable_Potion_Small, "Inventory.Item.Consumable.Potion.Small", "Small Potion");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Consumable_Potion_Large, "Inventory.Item.Consumable.Potion.Large", "Large Potion");

	// Resources
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Resource_Seed, "Inventory.Item.Resource.Seed", "Seed");
}

// ============================================
// Effect Category Tags
// ============================================
namespace Inventory::EffectCategory
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Weapon, "Inventory.EffectCategory.Weapon", "Effect category for weapon slots");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Armor, "Inventory.EffectCategory.Armor", "Effect category for armor slots");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(SetBonus, "Inventory.EffectCategory.SetBonus", "Effect category for set bonuses");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item, "Inventory.EffectCategory.Item", "Effect category for passive item effects");
}

// ============================================
// Rarity Tags
// ============================================
namespace Inventory::Rarity
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Common, "Inventory.Item.Rarity.Common", "Common rarity - white/grey items");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Uncommon, "Inventory.Item.Rarity.Uncommon", "Uncommon rarity - green items");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Rare, "Inventory.Item.Rarity.Rare", "Rare rarity - blue items");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Epic, "Inventory.Item.Rarity.Epic", "Epic rarity - purple items");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Legendary, "Inventory.Item.Rarity.Legendary", "Legendary rarity - orange/gold items");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Mythic, "Inventory.Item.Rarity.Mythic", "Mythic rarity - red items");
}
