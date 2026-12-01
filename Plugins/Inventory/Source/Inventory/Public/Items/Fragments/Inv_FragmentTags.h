#pragma once

#include "NativeGameplayTags.h"

namespace FragmentTags
{
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(GridFragment);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(IconFragment);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(TextFragment);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(ItemNameFragment);  // For TextFragments that override the item's display name
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(PrimaryStatFragment);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(StackableFragment);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(ConsumableFragment);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(EquipmentFragment);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(DescriptionFragment);

	UE_DECLARE_GAMEPLAY_TAG_EXTERN(ItemTypeFragment);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(ItemRarityFragment);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(FlavorTextFragment);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(SellValueFragment);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(BuyValueFragment);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(RequiredLevelFragment);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(MeshFragment);

	// Dynamic Fragments (UObject-based, mutable at runtime)
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(TickFragment);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(TimerFragment);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(PerishableFragment);

	// GAS Fragments (Gameplay Ability System integration)
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(AttributeModifierFragment);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(AbilityGrantFragment);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(SetMembershipFragment);

	// Item Progression Fragments
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(LevelFragment);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(QualityFragment);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(RarityFragment);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(ScalingFragment);

	// Socket System Fragments
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(SocketFragment);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(EnhancementFragment);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(RuneFragment);

	// Modifier Category Tags
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(ItemAttributeFragment);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(ItemBuffFragment);

}