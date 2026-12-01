#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "EquipmentManagement/Inv_EquipmentTypes.h"
#include "Inv_HotbarTypes.generated.h"

// Forward declarations
class UInv_InventoryItem;

/**
 * Mode for hotbar data source.
 * Determines where the hotbar slots reference items from.
 */
UENUM(BlueprintType)
enum class EInv_HotbarMode : uint8
{
	/** Slots reference InventoryItems directly (Minecraft-style consumables/items) */
	Inventory,
	/** Slots derived from EquipSlots of a specific type (Elden Ring-style weapon cycling) */
	Equipment
};

/**
 * A single slot entry in the hotbar.
 * Can reference either an inventory item directly or an equipment slot.
 * The interpretation depends on the HotbarComponent's EInv_HotbarMode.
 */
USTRUCT(BlueprintType)
struct INVENTORY_API FInv_HotbarSlotEntry
{
	GENERATED_BODY()

	FInv_HotbarSlotEntry() = default;

	/**
	 * For Inventory mode: direct reference to an inventory item.
	 * For Equipment mode: not used (EquipSlotKey is used instead).
	 */
	UPROPERTY()
	TWeakObjectPtr<UInv_InventoryItem> AssignedItem;

	/**
	 * For Equipment mode: which equipment slot this hotbar slot represents.
	 * For Inventory mode: not used.
	 */
	UPROPERTY()
	FInv_EquipSlotKey EquipSlotKey;

	/** Check if this slot has an assigned item or valid equip slot reference */
	bool IsOccupied() const
	{
		return AssignedItem.IsValid() || EquipSlotKey.IsValid();
	}

	/** Check if this slot has a direct item reference */
	bool HasAssignedItem() const
	{
		return AssignedItem.IsValid();
	}

	/** Check if this slot references an equipment slot */
	bool HasEquipSlotReference() const
	{
		return EquipSlotKey.IsValid();
	}

	/** Get the assigned item (may return nullptr) */
	UInv_InventoryItem* GetAssignedItem() const
	{
		return AssignedItem.Get();
	}

	/** Clear all references */
	void Clear()
	{
		AssignedItem.Reset();
		EquipSlotKey = FInv_EquipSlotKey();
	}

	/** Create an entry from an inventory item */
	static FInv_HotbarSlotEntry FromItem(UInv_InventoryItem* Item)
	{
		FInv_HotbarSlotEntry Entry;
		Entry.AssignedItem = Item;
		return Entry;
	}

	/** Create an entry from an equipment slot key */
	static FInv_HotbarSlotEntry FromEquipSlot(const FInv_EquipSlotKey& SlotKey)
	{
		FInv_HotbarSlotEntry Entry;
		Entry.EquipSlotKey = SlotKey;
		return Entry;
	}
};

/**
 * Delegate signature for hotbar slot changes.
 * @param SlotIndex The index of the slot that changed
 * @param Item The new item in the slot (may be nullptr if cleared)
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnHotbarSlotChanged, uint8, SlotIndex, UInv_InventoryItem*, Item);

/**
 * Delegate signature for selected slot changes.
 * @param NewSlotIndex The newly selected slot index
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnHotbarSelectedSlotChanged, uint8, NewSlotIndex);

/**
 * Delegate signature for hotbar cycling.
 * @param Direction +1 for next, -1 for previous
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnHotbarCycled, int32, Direction);
