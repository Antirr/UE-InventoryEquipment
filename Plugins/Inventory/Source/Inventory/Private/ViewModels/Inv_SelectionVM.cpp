#include "ViewModels/Inv_SelectionVM.h"
#include "ViewModels/Inv_ItemVM.h"
#include "ViewModels/Inv_ItemContainerVM.h"
#include "ViewModels/Inv_GridSlotVM.h"
#include "Components/SlateWrapperTypes.h"
#include "GameFramework/PlayerState.h"

// ============================================
// Local Selection Commands
// ============================================

void UInv_SelectionVM::SetActiveContainer(UInv_ItemContainerVM* Container, bool bIsShared)
{
	// Early exit if container hasn't changed
	if (ActiveContainer == Container && bIsViewingSharedContainer == bIsShared)
	{
		return;
	}

	// If leaving a shared container, clear remote selections
	if (bIsViewingSharedContainer && (!bIsShared || ActiveContainer != Container))
	{
		ClearRemoteSelections();
	}

	// Set the new active container
	ActiveContainer = Container;
	bIsViewingSharedContainer = bIsShared;

	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(ActiveContainer);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(HasActiveContainer);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(bIsViewingSharedContainer);

	// Auto-select the first item in the container, or clear if empty
	if (IsValid(ActiveContainer) && ActiveContainer->HasItems())
	{
		UInv_ItemVM* FirstItem = ActiveContainer->GetFirstItem();
		SelectedItem = FirstItem;
	}
	else
	{
		SelectedItem = nullptr;
	}

	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(SelectedItem);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(HasSelectedItem);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetSelectionVisibility);

	// Always broadcast selection change for local UI updates (description timer, etc.)
	// This fires for auto-selected first item when switching containers
	UInv_GridSlotVM* SelectedSlot = nullptr;
	if (SelectedItem && IsValid(ActiveContainer))
	{
		SelectedSlot = ActiveContainer->GetSlotAt(SelectedItem->SlotIndex);
	}
	OnLocalSelectionChanged.Broadcast(SelectedItem, SelectedSlot);
}

void UInv_SelectionVM::SetSelectedItem(UInv_ItemVM* ItemVM)
{
	// Early exit if item hasn't changed
	if (SelectedItem == ItemVM)
	{
		return;
	}

	SelectedItem = ItemVM;
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(SelectedItem);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(HasSelectedItem);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetSelectionVisibility);

	// Broadcast selection change for UI and multiplayer
	UInv_GridSlotVM* SelectedSlot = nullptr;
	if (SelectedItem && IsValid(ActiveContainer))
	{
		SelectedSlot = ActiveContainer->GetSlotAt(SelectedItem->SlotIndex);
	}
	OnLocalSelectionChanged.Broadcast(SelectedItem, SelectedSlot);
}

void UInv_SelectionVM::SetHoveredSlotByOrigin(int32 OriginSlotIndex)
{
	// Early exit if origin hasn't changed
	if (HoveredOriginSlotIndex == OriginSlotIndex)
	{
		return;
	}

	// Unhighlight previous item's slots via container
	if (HoveredOriginSlotIndex != INDEX_NONE && IsValid(ActiveContainer))
	{
		ActiveContainer->HighlightItemSlots(HoveredOriginSlotIndex, false);
	}

	HoveredOriginSlotIndex = OriginSlotIndex;

	// Get the new slot and highlight via container
	HoveredSlot = nullptr;
	if (OriginSlotIndex != INDEX_NONE && IsValid(ActiveContainer))
	{
		HoveredSlot = ActiveContainer->GetSlotAt(OriginSlotIndex);
		ActiveContainer->HighlightItemSlots(OriginSlotIndex, true);
	}

	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(HoveredSlot);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(HasHoveredSlot);
}

void UInv_SelectionVM::SetHoveredSlot(UInv_GridSlotVM* Slot)
{
	int32 OriginSlotIndex = INDEX_NONE;
	if (IsValid(Slot))
	{
		OriginSlotIndex = Slot->OriginSlotIndex;
	}
	SetHoveredSlotByOrigin(OriginSlotIndex);
}

void UInv_SelectionVM::ClearSelection()
{
	bool bItemChanged = SelectedItem != nullptr;
	bool bSlotChanged = HoveredSlot != nullptr || HoveredOriginSlotIndex != INDEX_NONE;

	// Unhighlight any hovered item's slots via container
	if (HoveredOriginSlotIndex != INDEX_NONE && IsValid(ActiveContainer))
	{
		ActiveContainer->HighlightItemSlots(HoveredOriginSlotIndex, false);
	}

	SelectedItem = nullptr;
	HoveredSlot = nullptr;
	HoveredOriginSlotIndex = INDEX_NONE;

	if (bItemChanged)
	{
		UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(SelectedItem);
		UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(HasSelectedItem);
		UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetSelectionVisibility);
	}

	if (bSlotChanged)
	{
		UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(HoveredSlot);
		UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(HasHoveredSlot);
	}

	// Broadcast selection cleared for shared container replication
	if (bIsViewingSharedContainer && bItemChanged)
	{
		OnLocalSelectionChanged.Broadcast(nullptr, nullptr);
	}
}

void UInv_SelectionVM::ClearAll()
{
	ClearSelection();
	ClearPickedUpItem();
	ClearRemoteSelections();

	if (ActiveContainer != nullptr || bIsViewingSharedContainer)
	{
		ActiveContainer = nullptr;
		bIsViewingSharedContainer = false;
		UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(ActiveContainer);
		UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(HasActiveContainer);
		UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(bIsViewingSharedContainer);
	}
}

// ============================================
// Picked Up Item (Drag State)
// ============================================

void UInv_SelectionVM::SetPickedUpItem(UInv_ItemVM* ItemVM)
{
	if (!IsValid(ItemVM))
	{
		return;
	}

	PickedUpItem = ItemVM;

	// The picked up item also becomes the selected item
	SetSelectedItem(ItemVM);

	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(PickedUpItem);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(HasPickedUpItem);

	// Notify UI to create cursor-following HoverItem widget
	OnItemPickedUp.Broadcast(ItemVM);

	UE_LOG(LogTemp, Log, TEXT("SelectionVM::SetPickedUpItem: Picked up '%s'"),
		*ItemVM->GetDisplayName().ToString());
}

void UInv_SelectionVM::ClearPickedUpItem()
{
	if (!PickedUpItem)
	{
		return;
	}

	UInv_ItemVM* ClearedItem = PickedUpItem;
	PickedUpItem = nullptr;

	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(PickedUpItem);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(HasPickedUpItem);

	// Notify UI to destroy HoverItem widget
	OnPickedUpItemCleared.Broadcast(ClearedItem);

	UE_LOG(LogTemp, Log, TEXT("SelectionVM::ClearPickedUpItem: Cleared '%s'"),
		*ClearedItem->GetDisplayName().ToString());
}

bool UInv_SelectionVM::HasPickedUpItem() const
{
	return IsValid(PickedUpItem);
}

// ============================================
// Multiplayer Selection Commands
// ============================================

void UInv_SelectionVM::OnRemotePlayerSelectionChanged(APlayerState* Player, UInv_ItemVM* SelectedItemVM, UInv_GridSlotVM* SelectedSlotVM, FLinearColor PlayerColor)
{
	if (!Player) return;

	int32 ExistingIndex = RemoteSelections.IndexOfByPredicate([Player](const FInv_RemoteSelection& Entry)
	{
		return Entry.Player.Get() == Player;
	});

	if (SelectedItemVM || SelectedSlotVM)
	{
		FInv_RemoteSelection Selection;
		Selection.Player = Player;
		Selection.SelectedItem = SelectedItemVM;
		Selection.SelectedSlot = SelectedSlotVM;
		Selection.SelectionColor = PlayerColor;

		if (ExistingIndex != INDEX_NONE)
		{
			RemoteSelections[ExistingIndex] = Selection;
		}
		else
		{
			RemoteSelections.Add(Selection);
		}
	}
	else
	{
		if (ExistingIndex != INDEX_NONE)
		{
			RemoteSelections.RemoveAt(ExistingIndex);
		}
	}

	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(RemoteSelections);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(HasRemoteSelections);
}

void UInv_SelectionVM::OnRemotePlayerLeftContainer(APlayerState* Player)
{
	if (!Player) return;

	int32 RemovedCount = RemoteSelections.RemoveAll([Player](const FInv_RemoteSelection& Entry)
	{
		return Entry.Player.Get() == Player;
	});

	if (RemovedCount > 0)
	{
		UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(RemoteSelections);
		UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(HasRemoteSelections);
	}
}

void UInv_SelectionVM::ClearRemoteSelections()
{
	if (RemoteSelections.Num() > 0)
	{
		RemoteSelections.Empty();
		UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(RemoteSelections);
		UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(HasRemoteSelections);
	}
}

// ============================================
// Selection Queries
// ============================================

bool UInv_SelectionVM::IsSelectedByLocalPlayer(UInv_ItemVM* ItemVM) const
{
	return IsValid(ItemVM) && SelectedItem == ItemVM;
}

bool UInv_SelectionVM::IsSelectedByRemotePlayer(UInv_ItemVM* ItemVM) const
{
	if (!IsValid(ItemVM)) return false;

	for (const FInv_RemoteSelection& Selection : RemoteSelections)
	{
		if (Selection.SelectedItem.Get() == ItemVM)
		{
			return true;
		}
	}
	return false;
}

bool UInv_SelectionVM::IsSelectedByAnyPlayer(UInv_ItemVM* ItemVM) const
{
	return IsSelectedByLocalPlayer(ItemVM) || IsSelectedByRemotePlayer(ItemVM);
}

APlayerState* UInv_SelectionVM::GetRemotePlayerSelectingItem(UInv_ItemVM* ItemVM) const
{
	if (!IsValid(ItemVM)) return nullptr;

	for (const FInv_RemoteSelection& Selection : RemoteSelections)
	{
		if (Selection.SelectedItem.Get() == ItemVM)
		{
			return Selection.Player.Get();
		}
	}
	return nullptr;
}

FLinearColor UInv_SelectionVM::GetSelectionColorForItem(UInv_ItemVM* ItemVM) const
{
	if (!IsValid(ItemVM))
	{
		return FLinearColor::Transparent;
	}

	// Local player takes priority
	if (SelectedItem == ItemVM)
	{
		return LocalPlayerSelectionColor;
	}

	// Check remote players
	for (const FInv_RemoteSelection& Selection : RemoteSelections)
	{
		if (Selection.SelectedItem.Get() == ItemVM)
		{
			return Selection.SelectionColor;
		}
	}

	return FLinearColor::Transparent;
}

bool UInv_SelectionVM::IsSlotHoveredByLocalPlayer(UInv_GridSlotVM* SlotVM) const
{
	return IsValid(SlotVM) && HoveredSlot == SlotVM;
}

bool UInv_SelectionVM::IsSlotSelectedByRemotePlayer(UInv_GridSlotVM* SlotVM) const
{
	if (!IsValid(SlotVM)) return false;

	for (const FInv_RemoteSelection& Selection : RemoteSelections)
	{
		if (Selection.SelectedSlot.Get() == SlotVM)
		{
			return true;
		}
	}
	return false;
}

// ============================================
// FieldNotify Getters
// ============================================

bool UInv_SelectionVM::HasSelectedItem() const
{
	return IsValid(SelectedItem);
}

bool UInv_SelectionVM::HasActiveContainer() const
{
	return IsValid(ActiveContainer);
}

bool UInv_SelectionVM::HasHoveredSlot() const
{
	return IsValid(HoveredSlot);
}

bool UInv_SelectionVM::HasRemoteSelections() const
{
	return RemoteSelections.Num() > 0;
}

ESlateVisibility UInv_SelectionVM::GetSelectionVisibility() const
{
	return HasSelectedItem() ? ESlateVisibility::Visible : ESlateVisibility::Collapsed;
}
