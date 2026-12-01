#include "Widgets/Inventory/Slots/Inv_DisplaySlot.h"
#include "ViewModels/Inv_EquipSlotVM.h"
#include "ViewModels/Inv_ItemVM.h"
#include "Widgets/Inventory/SlottedItems/Inv_SlottedItem.h"
#include "Components/NamedSlot.h"
#include "Components/TextBlock.h"

// ============================================
// Lifecycle
// ============================================

void UInv_DisplaySlot::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	UpdateKeybindText();
}

// ============================================
// Slot Identity
// ============================================

void UInv_DisplaySlot::SetSlotIdentity(const FGameplayTag& InTag, uint8 InIndex)
{
	EquipSlotTag = InTag;
	SlotIndex = InIndex;
	UpdateKeybindText();
}

// ============================================
// Private Helpers
// ============================================

void UInv_DisplaySlot::UpdateKeybindText()
{
	if (Text_Keybind)
	{
		if (bShowKeybind)
		{
			// Display 1-based index (slot 0 = "1", slot 9 = "0")
			FText KeyText = (SlotIndex < 9)
				? FText::AsNumber(SlotIndex + 1)
				: FText::FromString(TEXT("0"));
			Text_Keybind->SetText(KeyText);
			Text_Keybind->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
		else
		{
			Text_Keybind->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
}

// ============================================
// UInv_FocusableWidget Overrides
// ============================================

void UInv_DisplaySlot::HandleClicked()
{
	// Display slots may optionally allow item activation
	if (bAllowItemInteraction && SlottedItemWidget)
	{
		// TODO: Trigger item activation via hotbar
	}
}

void UInv_DisplaySlot::HandleHovered()
{
	SetSelectionVisible(true);
}

void UInv_DisplaySlot::HandleUnhovered()
{
	SetSelectionVisible(false);
}
