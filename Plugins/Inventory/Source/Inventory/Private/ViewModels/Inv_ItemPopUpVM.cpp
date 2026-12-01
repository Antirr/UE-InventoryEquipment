#include "ViewModels/Inv_ItemPopUpVM.h"
#include "ViewModels/Inv_ItemVM.h"
#include "ViewModels/Inv_SelectionVM.h"
#include "ViewModels/Inv_GridSlotVM.h"

#define LOCTEXT_NAMESPACE "ItemPopUpVM"

void UInv_ItemPopUpVM::SetTargetItem(UInv_ItemVM* InItemVM, UInv_SelectionVM* InSelectionVM)
{
	TargetItem = InItemVM;
	SelectionVM = InSelectionVM;

	// Reset split amount to 1
	SplitAmount = 1;

	// Broadcast all field changes
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetPrimaryActionText);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetPrimaryActionVisibility);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetDropVisibility);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetSplitVisibility);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetMaxSplitAmount);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(SplitAmount);
}

// ============================================
// Primary Action (Equip/Unequip or Consume)
// ============================================

FText UInv_ItemPopUpVM::GetPrimaryActionText() const
{
	if (!IsValid(TargetItem))
	{
		return FText::GetEmpty();
	}

	// Equipment takes priority over consumable
	if (TargetItem->bIsEquipment)
	{
		if (TargetItem->bIsEquipped)
		{
			return LOCTEXT("Unequip", "Unequip");
		}
		return LOCTEXT("Equip", "Equip");
	}

	if (TargetItem->bIsConsumable)
	{
		return LOCTEXT("Use", "Use");
	}

	return FText::GetEmpty();
}

ESlateVisibility UInv_ItemPopUpVM::GetPrimaryActionVisibility() const
{
	if (!IsValid(TargetItem))
	{
		return ESlateVisibility::Collapsed;
	}

	// Show if item is equippable OR consumable
	if (TargetItem->bIsEquipment || TargetItem->bIsConsumable)
	{
		return ESlateVisibility::Visible;
	}

	return ESlateVisibility::Collapsed;
}

bool UInv_ItemPopUpVM::IsPrimaryActionEquipment() const
{
	return IsValid(TargetItem) && TargetItem->bIsEquipment;
}

void UInv_ItemPopUpVM::ExecutePrimaryAction()
{
	if (!IsValid(TargetItem))
	{
		return;
	}

	if (TargetItem->bIsEquipment)
	{
		// Toggle equipped state
		bool bNewEquippedState = !TargetItem->bIsEquipped;

		// TODO: Call server RPC to equip/unequip
		// For now, just broadcast the event
		OnEquipAction.Broadcast(TargetItem, bNewEquippedState);
	}
	else if (TargetItem->bIsConsumable)
	{
		// TODO: Call server RPC to consume item
		OnConsumeAction.Broadcast(TargetItem);
	}

	OnActionExecuted.Broadcast();
}

// ============================================
// Drop Action
// ============================================

ESlateVisibility UInv_ItemPopUpVM::GetDropVisibility() const
{
	// Drop is always available if we have a valid item
	if (!IsValid(TargetItem))
	{
		return ESlateVisibility::Collapsed;
	}

	return ESlateVisibility::Visible;
}

void UInv_ItemPopUpVM::ExecuteDropAction()
{
	if (!IsValid(TargetItem))
	{
		return;
	}

	// Broadcast drop action for external handling (Blueprint/InventoryComponent)
	// The actual drop-to-world logic is handled by the inventory system
	OnDropAction.Broadcast(TargetItem);
	OnActionExecuted.Broadcast();
}

// ============================================
// Split Action
// ============================================

ESlateVisibility UInv_ItemPopUpVM::GetSplitVisibility() const
{
	if (!IsValid(TargetItem))
	{
		return ESlateVisibility::Collapsed;
	}

	// Only show split for stackable items with count > 1
	if (TargetItem->bIsStackable && TargetItem->StackCount > 1)
	{
		return ESlateVisibility::Visible;
	}

	return ESlateVisibility::Collapsed;
}

int32 UInv_ItemPopUpVM::GetMaxSplitAmount() const
{
	if (!IsValid(TargetItem))
	{
		return 1;
	}

	// Can split up to StackCount - 1 (must leave at least 1)
	return FMath::Max(1, TargetItem->StackCount - 1);
}

void UInv_ItemPopUpVM::ExecuteSplitAction()
{
	if (!IsValid(TargetItem))
	{
		return;
	}

	// Clamp split amount to valid range
	int32 ValidSplitAmount = FMath::Clamp(SplitAmount, GetMinSplitAmount(), GetMaxSplitAmount());

	// TODO: Call server RPC to split stack
	OnSplitAction.Broadcast(TargetItem, ValidSplitAmount);
	OnActionExecuted.Broadcast();
}

#undef LOCTEXT_NAMESPACE
