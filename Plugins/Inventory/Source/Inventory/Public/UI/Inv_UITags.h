#pragma once

#include "CoreMinimal.h"
#include "NativeGameplayTags.h"

namespace InvUITags
{
	// UI Layer Tags - used for widget stack management
	// Order (bottom to top): Game < Overlay < Menu < Modal
	INVENTORY_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Layer_Game);      // HUD, persistent game UI
	INVENTORY_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Layer_Overlay);   // Inventory, Equipment (main interactive widgets)
	INVENTORY_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Layer_Menu);      // Item popups, context menus
	INVENTORY_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Layer_Modal);     // Confirmation dialogs, full-screen modals

	// Widget Type Tags - used for widget identification
	INVENTORY_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Widget_Inventory);
	INVENTORY_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Widget_ItemPopup);
	INVENTORY_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Widget_ItemDescription);
	INVENTORY_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Widget_CharacterDisplay);

	// NOTE: Item Description uses FragmentTags directly as container tags
	// (e.g., FragmentTags::TextFragment, FragmentTags::DescriptionFragment)
	// This allows FragmentContainers to filter by the same tags that fragments use
}
