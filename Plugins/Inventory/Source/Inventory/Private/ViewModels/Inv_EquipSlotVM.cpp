#include "ViewModels/Inv_EquipSlotVM.h"
#include "ViewModels/Inv_ItemVM.h"
#include "ViewModels/Inv_SelectionVM.h"
#include "Engine/Texture2D.h"
#include "Settings/Inv_DeveloperSettings.h"
#include "EquipmentManagement/Inv_EquipmentComponent.h"
#include "InventoryManagement/Components/Inv_InventoryComponent.h"
#include "InventoryManagement/Utils/Inv_InventoryStatics.h"
#include "Items/Inv_InventoryItem.h"

void UInv_EquipSlotVM::Deinitialize()
{
	// Unbind from EquipmentComponent delegates to prevent dangling callbacks
	if (EquipmentComponent.IsValid())
	{
		EquipmentComponent->OnEquipmentSlotEquipped.RemoveDynamic(this, &ThisClass::OnEquipmentSlotEquippedHandler);
		EquipmentComponent->OnEquipmentSlotUnequipped.RemoveDynamic(this, &ThisClass::OnEquipmentSlotUnequippedHandler);
	}

	Super::Deinitialize();
}

void UInv_EquipSlotVM::SetupSlot(const FGameplayTag& InEquipmentTypeTag, uint8 InSlotIndex,
								 UInv_EquipmentComponent* InEquipmentComponent)
{
	// Unbind from previous EquipmentComponent if different
	if (EquipmentComponent.IsValid() && EquipmentComponent.Get() != InEquipmentComponent)
	{
		EquipmentComponent->OnEquipmentSlotEquipped.RemoveDynamic(this, &ThisClass::OnEquipmentSlotEquippedHandler);
		EquipmentComponent->OnEquipmentSlotUnequipped.RemoveDynamic(this, &ThisClass::OnEquipmentSlotUnequippedHandler);
	}

	EquipmentTypeTag = InEquipmentTypeTag;
	SlotIndex = InSlotIndex;
	EquipmentComponent = InEquipmentComponent;

	// Reset cached icon so it gets reloaded for the new slot type
	CachedEmptySlotIcon.Reset();
	bEmptyIconLoadAttempted = false;

	UE_LOG(LogTemp, Log, TEXT("EquipSlotVM::SetupSlot: Configured slot %s[%d], EquipmentComponent: %s"),
		*EquipmentTypeTag.ToString(), SlotIndex,
		InEquipmentComponent ? *InEquipmentComponent->GetName() : TEXT("nullptr"));

	// Bind to EquipmentComponent delegates for slot change notifications
	if (InEquipmentComponent)
	{
		InEquipmentComponent->OnEquipmentSlotEquipped.AddDynamic(this, &ThisClass::OnEquipmentSlotEquippedHandler);
		InEquipmentComponent->OnEquipmentSlotUnequipped.AddDynamic(this, &ThisClass::OnEquipmentSlotUnequippedHandler);
	}

	// Sync with EquipmentComponent - check if there's already an equipped item for this slot
	EquippedItem = nullptr;
	if (InEquipmentComponent)
	{
		FInv_EquipSlotKey SlotKey = GetSlotKey();
		if (UInv_InventoryItem* ExistingItem = InEquipmentComponent->GetEquippedItem(SlotKey))
		{
			// Get the ItemVM for this inventory item
			UInv_ItemVM* ItemVM = ExistingItem->GetItemVM();
			if (ItemVM)
			{
				EquippedItem = ItemVM;
				EquippedItem->bIsEquipped = true;
				UE_LOG(LogTemp, Log, TEXT("EquipSlotVM::SetupSlot: Synced existing equipped item '%s' for slot %s[%d]"),
					*EquippedItem->GetDisplayName().ToString(),
					*EquipmentTypeTag.ToString(), SlotIndex);
			}
			else
			{
				UE_LOG(LogTemp, Warning, TEXT("EquipSlotVM::SetupSlot: EquippedItem %s has no ItemVM!"),
					*ExistingItem->GetName());
			}
		}
	}

	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(EquipmentTypeTag);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(SlotIndex);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(EquippedItem);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(IsOccupied);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(IsEmpty);

	BroadcastVisualChanges();
}

FInv_EquipSlotKey UInv_EquipSlotVM::GetSlotKey() const
{
	return FInv_EquipSlotKey::Make(EquipmentTypeTag, SlotIndex);
}

bool UInv_EquipSlotVM::EquipItem(UInv_ItemVM* ItemVM)
{
	if (!CanEquipItem(ItemVM))
	{
		UE_LOG(LogTemp, Warning, TEXT("EquipSlotVM::EquipItem: Cannot equip item to slot %s[%d]"),
			*EquipmentTypeTag.ToString(), SlotIndex);
		return false;
	}

	// Unequip current item first if occupied
	UInv_ItemVM* PreviousItem = nullptr;
	if (EquippedItem)
	{
		PreviousItem = UnequipItem();
	}

	// Persist to EquipmentComponent first (authoritative source)
	if (EquipmentComponent.IsValid())
	{
		UInv_InventoryItem* InventoryItem = ItemVM->GetInventoryItem();
		if (InventoryItem)
		{
			FInv_EquipSlotKey SlotKey = GetSlotKey();

			// Set flag to ignore our own broadcast (we already update ourselves below)
			bIgnoreNextBroadcast = true;

			if (!EquipmentComponent->EquipItemToSlot(InventoryItem, SlotKey))
			{
				bIgnoreNextBroadcast = false;  // Reset flag on failure
				UE_LOG(LogTemp, Warning, TEXT("EquipSlotVM::EquipItem: EquipmentComponent failed to equip %s to slot %s"),
					*ItemVM->GetDisplayName().ToString(), *SlotKey.ToString());
				return false;
			}
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("EquipSlotVM::EquipItem: ItemVM has no InventoryItem!"));
		}
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("EquipSlotVM::EquipItem: No EquipmentComponent - equip will not persist!"));
	}

	// Equip the new item (VM state)
	EquippedItem = ItemVM;

	// Update the item's equipped state
	if (EquippedItem)
	{
		EquippedItem->bIsEquipped = true;
		UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(EquippedItem);
	}

	UE_LOG(LogTemp, Log, TEXT("EquipSlotVM::EquipItem: Equipped item '%s' to slot %s[%d]"),
		ItemVM ? *ItemVM->GetDisplayName().ToString() : TEXT("nullptr"),
		*EquipmentTypeTag.ToString(), SlotIndex);

	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(EquippedItem);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(IsOccupied);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(IsEmpty);

	BroadcastVisualChanges();

	// Notify EquipSlotVM-specific listeners
	OnItemEquipped.Broadcast(this, ItemVM);

	// Note: EquipmentComponent handles buff application via Handler pattern
	// The EquipItemToSlot call above triggers OnItemEquippedToSlot -> EquipmentHandler->OnItemEquippedToSlot

	return true;
}

UInv_ItemVM* UInv_EquipSlotVM::UnequipItem()
{
	if (!EquippedItem)
	{
		UE_LOG(LogTemp, Log, TEXT("EquipSlotVM::UnequipItem: Slot %s[%d] is already empty"),
			*EquipmentTypeTag.ToString(), SlotIndex);
		return nullptr;
	}

	UInv_ItemVM* UnequippedItem = EquippedItem;

	UE_LOG(LogTemp, Log, TEXT("EquipSlotVM::UnequipItem: Unequipping item '%s' from slot %s[%d]"),
		*UnequippedItem->GetDisplayName().ToString(),
		*EquipmentTypeTag.ToString(), SlotIndex);

	// Remove from EquipmentComponent (authoritative source)
	if (EquipmentComponent.IsValid())
	{
		FInv_EquipSlotKey SlotKey = GetSlotKey();

		// Set flag to ignore our own broadcast (we already update ourselves below)
		bIgnoreNextBroadcast = true;

		EquipmentComponent->UnequipItemFromSlot(SlotKey);
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("EquipSlotVM::UnequipItem: No EquipmentComponent - unequip will not persist!"));
	}

	// Update the item's equipped state
	UnequippedItem->bIsEquipped = false;

	// Clear the slot (VM state)
	EquippedItem = nullptr;

	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(EquippedItem);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(IsOccupied);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(IsEmpty);

	BroadcastVisualChanges();

	// Notify EquipSlotVM-specific listeners
	OnItemUnequipped.Broadcast(this, UnequippedItem);

	// Note: EquipmentComponent handles buff removal via Handler pattern
	// The UnequipItemFromSlot call above triggers OnItemUnequippedFromSlot -> EquipmentHandler->OnItemUnequippedFromSlot

	return UnequippedItem;
}

bool UInv_EquipSlotVM::CanEquipItem(UInv_ItemVM* ItemVM) const
{
	if (!IsValid(ItemVM))
	{
		UE_LOG(LogTemp, Log, TEXT("CanEquipItem: ItemVM is invalid"));
		return false;
	}

	// Item must be equipment (has EquipmentFragment)
	if (!ItemVM->bIsEquipment)
	{
		UE_LOG(LogTemp, Log, TEXT("CanEquipItem: Item '%s' is not equipment (bIsEquipment=false)"),
			*ItemVM->GetDisplayName().ToString());
		return false;
	}

	if (!EquipmentTypeTag.IsValid())
	{
		UE_LOG(LogTemp, Log, TEXT("CanEquipItem: Slot has invalid EquipmentTypeTag"));
		return false;
	}

	if (!ItemVM->ItemType.IsValid())
	{
		UE_LOG(LogTemp, Log, TEXT("CanEquipItem: Item '%s' has invalid ItemType"),
			*ItemVM->GetDisplayName().ToString());
		return false;
	}

	if (bDirectMatch)
	{
		// Direct match: Item type matches slot type exactly or is a child
		// e.g., Slot "Inventory.Item.Armor.Torso" matches item "Inventory.Item.Armor.Torso"
		if (ItemVM->ItemType.MatchesTag(EquipmentTypeTag))
		{
			UE_LOG(LogTemp, Log, TEXT("CanEquipItem: Item '%s' ItemType=%s matches slot %s (direct)"),
				*ItemVM->GetDisplayName().ToString(),
				*ItemVM->ItemType.ToString(),
				*EquipmentTypeTag.ToString());
			return true;
		}

		UE_LOG(LogTemp, Log, TEXT("CanEquipItem: Item '%s' ItemType=%s does NOT match slot %s (direct match failed)"),
			*ItemVM->GetDisplayName().ToString(),
			*ItemVM->ItemType.ToString(),
			*EquipmentTypeTag.ToString());
		return false;
	}
	else
	{
		// Parent match: Check if item matches the slot's parent category
		// e.g., Slot "Inventory.Item.Weapon.Left" with parent "Inventory.Item.Weapon" matches item "Inventory.Item.Weapon.Sword"
		const FGameplayTag SlotParent = EquipmentTypeTag.RequestDirectParent();
		if (SlotParent.IsValid() && ItemVM->ItemType.MatchesTag(SlotParent))
		{
			UE_LOG(LogTemp, Log, TEXT("CanEquipItem: Item '%s' ItemType=%s matches slot %s via parent %s"),
				*ItemVM->GetDisplayName().ToString(),
				*ItemVM->ItemType.ToString(),
				*EquipmentTypeTag.ToString(),
				*SlotParent.ToString());
			return true;
		}

		UE_LOG(LogTemp, Log, TEXT("CanEquipItem: Item '%s' ItemType=%s does NOT match slot %s (parent match failed, parent=%s)"),
			*ItemVM->GetDisplayName().ToString(),
			*ItemVM->ItemType.ToString(),
			*EquipmentTypeTag.ToString(),
			SlotParent.IsValid() ? *SlotParent.ToString() : TEXT("invalid"));
		return false;
	}
}

bool UInv_EquipSlotVM::IsOccupied() const
{
	return IsValid(EquippedItem);
}

bool UInv_EquipSlotVM::IsEmpty() const
{
	return !IsOccupied();
}

void UInv_EquipSlotVM::SetEquipmentComponent(UInv_EquipmentComponent* InComponent)
{
	EquipmentComponent = InComponent;

	UE_LOG(LogTemp, Log, TEXT("EquipSlotVM::SetEquipmentComponent: Slot %s[%d] EquipmentComponent set to: %s"),
		*EquipmentTypeTag.ToString(), SlotIndex,
		InComponent ? *InComponent->GetName() : TEXT("nullptr"));
}

UInv_EquipmentComponent* UInv_EquipSlotVM::GetEquipmentComponent() const
{
	return EquipmentComponent.Get();
}

void UInv_EquipSlotVM::RequestEquip(UInv_ItemVM* ItemVM)
{
	UE_LOG(LogTemp, Log, TEXT("EquipSlotVM::RequestEquip: Requesting equip of item '%s' to slot %s[%d], EquipmentComponent: %s"),
		ItemVM ? *ItemVM->GetDisplayName().ToString() : TEXT("nullptr"),
		*EquipmentTypeTag.ToString(), SlotIndex,
		EquipmentComponent.IsValid() ? *EquipmentComponent->GetName() : TEXT("nullptr"));

	if (!CanEquipItem(ItemVM))
	{
		UE_LOG(LogTemp, Warning, TEXT("EquipSlotVM::RequestEquip: Item not compatible with slot %s[%d]"),
			*EquipmentTypeTag.ToString(), SlotIndex);
		return;
	}

	UInv_InventoryItem* InventoryItem = ItemVM ? ItemVM->GetInventoryItem() : nullptr;
	if (!InventoryItem)
	{
		UE_LOG(LogTemp, Warning, TEXT("EquipSlotVM::RequestEquip: ItemVM has no InventoryItem"));
		return;
	}

	// Use server RPC for authoritative equip
	// The server validates and broadcasts via OnEquipmentSlotEquipped
	// EquipSlotVM listens to that delegate to update its state
	if (EquipmentComponent.IsValid())
	{
		FInv_EquipSlotKey SlotKey = GetSlotKey();

		// Set flag to ignore our own broadcast (we'll get notified via delegate)
		bIgnoreNextBroadcast = true;

		// Call server RPC - server will validate and broadcast result
		EquipmentComponent->Server_EquipItemToSlot(InventoryItem, SlotKey);

		UE_LOG(LogTemp, Log, TEXT("EquipSlotVM::RequestEquip: Sent Server_EquipItemToSlot for '%s' to slot %s"),
			*ItemVM->GetDisplayName().ToString(), *SlotKey.ToString());
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("EquipSlotVM::RequestEquip: No EquipmentComponent - cannot request server equip"));
	}
}

UInv_ItemVM* UInv_EquipSlotVM::GetCompatiblePickedUpItem(UObject* WorldContextObject) const
{
	// Get the SelectionVM to check for picked up item
	UInv_SelectionVM* Selection = UInv_InventoryStatics::GetLocalSelectionVM(WorldContextObject);
	if (!Selection || !Selection->HasPickedUpItem())
	{
		return nullptr;
	}

	UInv_ItemVM* PickedUpItem = Selection->PickedUpItem;
	if (!IsValid(PickedUpItem))
	{
		return nullptr;
	}

	// Check compatibility
	if (!CanEquipItem(PickedUpItem))
	{
		return nullptr;
	}

	return PickedUpItem;
}

bool UInv_EquipSlotVM::TryEquipPickedUpItem(UObject* WorldContextObject)
{
	UE_LOG(LogTemp, Log, TEXT("EquipSlotVM::TryEquipPickedUpItem: Slot %s[%d] checking for picked up item"),
		*EquipmentTypeTag.ToString(), SlotIndex);

	UInv_ItemVM* PickedUpItem = GetCompatiblePickedUpItem(WorldContextObject);
	if (!PickedUpItem)
	{
		UE_LOG(LogTemp, Log, TEXT("EquipSlotVM::TryEquipPickedUpItem: No compatible picked up item for slot %s[%d]"),
			*EquipmentTypeTag.ToString(), SlotIndex);
		return false;
	}

	UE_LOG(LogTemp, Log, TEXT("EquipSlotVM::TryEquipPickedUpItem: Found compatible item '%s' for slot %s[%d]"),
		*PickedUpItem->GetDisplayName().ToString(),
		*EquipmentTypeTag.ToString(), SlotIndex);

	// Equip the item
	if (EquipItem(PickedUpItem))
	{
		// Clear the picked up item from selection
		if (UInv_SelectionVM* Selection = UInv_InventoryStatics::GetLocalSelectionVM(WorldContextObject))
		{
			Selection->ClearPickedUpItem();
		}
		UE_LOG(LogTemp, Log, TEXT("EquipSlotVM::TryEquipPickedUpItem: Successfully equipped '%s' to slot %s[%d]"),
			*PickedUpItem->GetDisplayName().ToString(),
			*EquipmentTypeTag.ToString(), SlotIndex);
		return true;
	}

	UE_LOG(LogTemp, Warning, TEXT("EquipSlotVM::TryEquipPickedUpItem: EquipItem failed for '%s'"),
		*PickedUpItem->GetDisplayName().ToString());
	return false;
}

void UInv_EquipSlotVM::HandleSlotClicked(UObject* WorldContextObject)
{
	UE_LOG(LogTemp, Log, TEXT("EquipSlotVM::HandleSlotClicked: Slot %s[%d], ClickBehavior: %s, IsOccupied: %s"),
		*EquipmentTypeTag.ToString(), SlotIndex,
		ClickBehavior == EInv_EquipSlotClickBehavior::EquipPickedUpItem ? TEXT("EquipPickedUpItem") : TEXT("OpenFilteredInventory"),
		IsOccupied() ? TEXT("true") : TEXT("false"));

	switch (ClickBehavior)
	{
	case EInv_EquipSlotClickBehavior::EquipPickedUpItem:
		HandleEquipPickedUpItemClick(WorldContextObject);
		break;

	case EInv_EquipSlotClickBehavior::OpenFilteredInventory:
		// Broadcast for Blueprint to show the filtered inventory popup
		UE_LOG(LogTemp, Log, TEXT("EquipSlotVM::HandleSlotClicked: Broadcasting OnRequestOpenFilteredInventory for slot type %s"),
			*EquipmentTypeTag.ToString());
		OnRequestOpenFilteredInventory.Broadcast(this, EquipmentTypeTag);
		break;
	}

	// Always broadcast the general click event
	OnEquipSlotClicked.Broadcast(this);
}

void UInv_EquipSlotVM::HandleEquipPickedUpItemClick(UObject* WorldContextObject)
{
	UInv_SelectionVM* Selection = UInv_InventoryStatics::GetLocalSelectionVM(WorldContextObject);
	if (!Selection)
	{
		UE_LOG(LogTemp, Warning, TEXT("EquipSlotVM::HandleEquipPickedUpItemClick: Could not get SelectionVM"));
		return;
	}

	const bool bHasPickedUpItem = Selection->HasPickedUpItem();
	const bool bSlotIsOccupied = IsOccupied();

	UE_LOG(LogTemp, Log, TEXT("EquipSlotVM::HandleEquipPickedUpItemClick: Slot %s[%d], HasPickedUpItem: %s, SlotOccupied: %s"),
		*EquipmentTypeTag.ToString(), SlotIndex,
		bHasPickedUpItem ? TEXT("true") : TEXT("false"),
		bSlotIsOccupied ? TEXT("true") : TEXT("false"));

	// Case 1: Slot is empty, no picked up item → do nothing
	if (!bSlotIsOccupied && !bHasPickedUpItem)
	{
		UE_LOG(LogTemp, Log, TEXT("EquipSlotVM::HandleEquipPickedUpItemClick: Empty slot, no picked up item - doing nothing"));
		return;
	}

	// Case 2: Slot is empty, has picked up item → equip if compatible
	if (!bSlotIsOccupied && bHasPickedUpItem)
	{
		UInv_ItemVM* PickedUpItem = Selection->PickedUpItem;
		if (CanEquipItem(PickedUpItem))
		{
			UE_LOG(LogTemp, Log, TEXT("EquipSlotVM::HandleEquipPickedUpItemClick: Equipping picked up item '%s'"),
				*PickedUpItem->GetDisplayName().ToString());
			EquipItem(PickedUpItem);
			// Use centralized clear which also destroys the HoverItem widget
			UInv_InventoryStatics::ClearPickedUpItem(WorldContextObject);
		}
		else
		{
			UE_LOG(LogTemp, Log, TEXT("EquipSlotVM::HandleEquipPickedUpItemClick: Picked up item not compatible with slot"));
		}
		return;
	}

	// Case 3: Slot is occupied, no picked up item → unequip and set as picked up
	if (bSlotIsOccupied && !bHasPickedUpItem)
	{
		UInv_ItemVM* UnequippedItem = UnequipItem();
		if (UnequippedItem)
		{
			UE_LOG(LogTemp, Log, TEXT("EquipSlotVM::HandleEquipPickedUpItemClick: Unequipped '%s', setting as picked up"),
				*UnequippedItem->GetDisplayName().ToString());
			// Use InventoryStatics to create HoverItem widget AND set SelectionVM state
			UInv_InventoryStatics::PickUpItem(WorldContextObject, UnequippedItem);
		}
		return;
	}

	// Case 4: Slot is occupied, has picked up item → swap if compatible
	if (bSlotIsOccupied && bHasPickedUpItem)
	{
		UInv_ItemVM* PickedUpItem = Selection->PickedUpItem;
		if (CanEquipItem(PickedUpItem))
		{
			// Unequip the current item first
			UInv_ItemVM* PreviousItem = UnequipItem();

			// Equip the picked up item
			EquipItem(PickedUpItem);

			// Set the previously equipped item as the new picked up item
			if (PreviousItem)
			{
				UE_LOG(LogTemp, Log, TEXT("EquipSlotVM::HandleEquipPickedUpItemClick: Swapped - equipped '%s', picked up '%s'"),
					*PickedUpItem->GetDisplayName().ToString(),
					*PreviousItem->GetDisplayName().ToString());

				// Clear current picked up item and pick up the previous item
				// PickUpItem handles clearing the old HoverItem and creating a new one
				UInv_InventoryStatics::PickUpItem(WorldContextObject, PreviousItem);
			}
			else
			{
				// Use centralized clear which also destroys the HoverItem widget
				UInv_InventoryStatics::ClearPickedUpItem(WorldContextObject);
			}
		}
		else
		{
			UE_LOG(LogTemp, Log, TEXT("EquipSlotVM::HandleEquipPickedUpItemClick: Cannot swap - picked up item not compatible with slot"));
		}
	}
}

UTexture2D* UInv_EquipSlotVM::GetEquipIcon() const
{
	// Return cached icon if valid
	if (CachedEmptySlotIcon.IsValid())
	{
		return CachedEmptySlotIcon.Get();
	}

	// Only attempt to load once per setup
	if (bEmptyIconLoadAttempted)
	{
		return nullptr;
	}

	bEmptyIconLoadAttempted = true;

	// Load from settings
	if (const UInv_DeveloperSettings* Settings = UInv_DeveloperSettings::Get())
	{
		UTexture2D* LoadedIcon = Settings->GetEmptySlotIcon(EquipmentTypeTag);
		if (LoadedIcon)
		{
			CachedEmptySlotIcon = LoadedIcon;
			return LoadedIcon;
		}
	}

	return nullptr;
}

FLinearColor UInv_EquipSlotVM::GetIconTint() const
{
	if (const UInv_DeveloperSettings* Settings = UInv_DeveloperSettings::Get())
	{
		return Settings->EmptySlotIconTint;
	}

	return FLinearColor(0.5f, 0.5f, 0.5f, 0.6f);
}

UTexture2D* UInv_EquipSlotVM::GetDisplayIcon() const
{
	if (IsValid(EquippedItem) && EquippedItem->Icon)
	{
		return EquippedItem->Icon;
	}

	return GetEquipIcon();
}

FSlateBrush UInv_EquipSlotVM::GetDisplayIconBrush() const
{
	FSlateBrush Brush;
	UTexture2D* DisplayIcon = GetDisplayIcon();

	if (DisplayIcon)
	{
		Brush.SetResourceObject(DisplayIcon);
		Brush.ImageSize = FVector2D(DisplayIcon->GetSizeX(), DisplayIcon->GetSizeY());
	}

	return Brush;
}

ESlateVisibility UInv_EquipSlotVM::GetEquippedIndicatorVisibility() const
{
	return IsOccupied() ? ESlateVisibility::Visible : ESlateVisibility::Collapsed;
}

ESlateVisibility UInv_EquipSlotVM::GetEmptySlotVisibility() const
{
	return IsEmpty() ? ESlateVisibility::Visible : ESlateVisibility::Collapsed;
}

FText UInv_EquipSlotVM::GetEquippedItemName() const
{
	if (IsValid(EquippedItem))
	{
		return EquippedItem->GetDisplayName();
	}

	return SlotDisplayName;
}

FLinearColor UInv_EquipSlotVM::GetEquippedItemRarityColor() const
{
	if (IsValid(EquippedItem))
	{
		return EquippedItem->GetRarityColor();
	}

	return FLinearColor::Gray;
}

void UInv_EquipSlotVM::BroadcastVisualChanges()
{
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetEquipIcon);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetIconTint);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetDisplayIcon);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetDisplayIconBrush);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetEquippedIndicatorVisibility);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetEmptySlotVisibility);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetEquippedItemName);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetEquippedItemRarityColor);
}

// ============================================
// EquipmentComponent Delegate Handlers
// ============================================

void UInv_EquipSlotVM::OnEquipmentSlotEquippedHandler(const FInv_EquipSlotKey& SlotKey, UInv_InventoryItem* Item)
{
	// Only respond if this is OUR slot
	if (SlotKey != GetSlotKey())
	{
		return;
	}

	UE_LOG(LogTemp, Log, TEXT("EquipSlotVM::OnEquipmentSlotEquippedHandler: Slot %s received equip broadcast, bIgnoreNextBroadcast=%s"),
		*SlotKey.ToString(), bIgnoreNextBroadcast ? TEXT("true") : TEXT("false"));

	// Skip if this is our own broadcast (we already updated ourselves)
	if (bIgnoreNextBroadcast)
	{
		bIgnoreNextBroadcast = false;
		return;
	}

	// External change - update our state
	if (Item)
	{
		UInv_ItemVM* ItemVM = Item->GetItemVM();
		if (ItemVM)
		{
			UE_LOG(LogTemp, Log, TEXT("EquipSlotVM::OnEquipmentSlotEquippedHandler: Updating slot %s with item '%s' from external change"),
				*SlotKey.ToString(), *ItemVM->GetDisplayName().ToString());

			EquippedItem = ItemVM;
			EquippedItem->bIsEquipped = true;

			UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(EquippedItem);
			UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(IsOccupied);
			UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(IsEmpty);

			BroadcastVisualChanges();

			OnItemEquipped.Broadcast(this, ItemVM);
		}
	}
}

void UInv_EquipSlotVM::OnEquipmentSlotUnequippedHandler(const FInv_EquipSlotKey& SlotKey, UInv_InventoryItem* Item)
{
	// Only respond if this is OUR slot
	if (SlotKey != GetSlotKey())
	{
		return;
	}

	UE_LOG(LogTemp, Log, TEXT("EquipSlotVM::OnEquipmentSlotUnequippedHandler: Slot %s received unequip broadcast, bIgnoreNextBroadcast=%s"),
		*SlotKey.ToString(), bIgnoreNextBroadcast ? TEXT("true") : TEXT("false"));

	// Skip if this is our own broadcast (we already updated ourselves)
	if (bIgnoreNextBroadcast)
	{
		bIgnoreNextBroadcast = false;
		return;
	}

	// External change - clear our state
	UInv_ItemVM* PreviousItem = EquippedItem;
	if (EquippedItem)
	{
		UE_LOG(LogTemp, Log, TEXT("EquipSlotVM::OnEquipmentSlotUnequippedHandler: Clearing slot %s from external change"),
			*SlotKey.ToString());

		EquippedItem->bIsEquipped = false;
	}
	EquippedItem = nullptr;

	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(EquippedItem);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(IsOccupied);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(IsEmpty);

	BroadcastVisualChanges();

	if (PreviousItem)
	{
		OnItemUnequipped.Broadcast(this, PreviousItem);
	}
}
