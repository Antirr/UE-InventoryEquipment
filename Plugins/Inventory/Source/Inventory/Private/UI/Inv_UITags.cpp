#include "UI/Inv_UITags.h"

namespace InvUITags
{
	// UI Layer Tags
	UE_DEFINE_GAMEPLAY_TAG(Layer_Game, "UI.Layer.Game");
	UE_DEFINE_GAMEPLAY_TAG(Layer_Menu, "UI.Layer.Menu");
	UE_DEFINE_GAMEPLAY_TAG(Layer_Overlay, "UI.Layer.Overlay");
	UE_DEFINE_GAMEPLAY_TAG(Layer_Modal, "UI.Layer.Modal");

	// Widget Type Tags
	UE_DEFINE_GAMEPLAY_TAG(Widget_Inventory, "UI.Widget.Inventory");
	UE_DEFINE_GAMEPLAY_TAG(Widget_ItemPopup, "UI.Widget.ItemPopup");
	UE_DEFINE_GAMEPLAY_TAG(Widget_ItemDescription, "UI.Widget.ItemDescription");
	UE_DEFINE_GAMEPLAY_TAG(Widget_CharacterDisplay, "UI.Widget.CharacterDisplay");

	// NOTE: Item Description uses FragmentTags directly as container tags
	// (see Inv_FragmentTags.h for the fragment tag definitions)
}
