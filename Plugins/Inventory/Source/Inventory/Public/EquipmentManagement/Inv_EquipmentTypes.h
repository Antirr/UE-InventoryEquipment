#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Items/Inv_InventoryItem.h"
#include "EquipmentManagement/EquipActor/Inv_WeaponActorBase.h"
#include "Inv_EquipmentTypes.generated.h"

// Forward declarations
struct FInv_EquipmentFragment;
struct FInv_AttributeModifierFragment;
struct FGameplayAbilitySpecHandle;

/**
 * Mesh type for equipment rendering.
 * Determines which actor class to use for weapons, or whether to merge to character mesh.
 *
 * This is the primary way to control how equipment is visually represented:
 * - Weapons typically use StaticMesh or SkeletalMesh (spawns pooled actor)
 * - Armor typically uses MeshMerge (swaps meshes on character)
 */
UENUM(BlueprintType)
enum class EInv_EquipmentMeshType : uint8
{
	/** Use static mesh weapon actor (swords, shields, etc.) */
	StaticMesh,
	/** Use skeletal mesh weapon actor (animated bows, staffs, etc.) */
	SkeletalMesh,
	/** Merge mesh onto character skeletal mesh (armor pieces) */
	MeshMerge,
	/** No visual representation (rings, amulets, passive items) */
	None
};

/**
 * Click behavior for equipment slots.
 * Determines what happens when an equip slot is clicked.
 */
UENUM(BlueprintType)
enum class EInv_EquipSlotClickBehavior : uint8
{
	/** Direct equip: clicking equips the currently picked up item if compatible */
	EquipPickedUpItem,
	/** Elden Ring style: clicking opens a filtered inventory popup to select equipment */
	OpenFilteredInventory
};

/**
 * Compound key uniquely identifying an equipment slot.
 * Combines EquipmentType tag with SlotIndex for multi-slot support (Elden Ring style).
 *
 * Examples:
 *   { Equipment.Slot.RightHand, 0 } - First right-hand weapon slot
 *   { Equipment.Slot.RightHand, 1 } - Second right-hand weapon slot
 *   { Equipment.Slot.Helmet, 0 }    - Single helmet slot (index always 0)
 */
USTRUCT(BlueprintType)
struct INVENTORY_API FInv_EquipSlotKey
{
	GENERATED_BODY()

	FInv_EquipSlotKey() = default;

	FInv_EquipSlotKey(const FGameplayTag& InEquipmentType, uint8 InSlotIndex = 0)
		: EquipmentType(InEquipmentType)
		, SlotIndex(InSlotIndex)
	{}

	/** Equipment type tag (e.g., Equipment.Slot.RightHand) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "EquipSlot",
			  meta = (Categories = "Equipment.Slot"))
	FGameplayTag EquipmentType;

	/** Index within this slot type (0-based, for multi-slot per tag). Max 255 slots per type. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "EquipSlot",
			  meta = (ClampMin = "0", ClampMax = "255"))
	uint8 SlotIndex = 0;

	/** Check if this key is valid (has a valid equipment type tag) */
	bool IsValid() const
	{
		return EquipmentType.IsValid();
	}

	/** Create a slot key from just a tag (SlotIndex = 0) */
	static FInv_EquipSlotKey Make(const FGameplayTag& Type, uint8 Index = 0)
	{
		return FInv_EquipSlotKey(Type, Index);
	}

	/** Equality comparison for TMap */
	bool operator==(const FInv_EquipSlotKey& Other) const
	{
		return EquipmentType.MatchesTagExact(Other.EquipmentType) && SlotIndex == Other.SlotIndex;
	}

	bool operator!=(const FInv_EquipSlotKey& Other) const
	{
		return !(*this == Other);
	}

	/** String representation for debugging */
	FString ToString() const
	{
		return FString::Printf(TEXT("%s[%d]"), *EquipmentType.ToString(), SlotIndex);
	}
};

/** Hash function for TMap/TSet support */
FORCEINLINE uint32 GetTypeHash(const FInv_EquipSlotKey& Key)
{
	return HashCombine(GetTypeHash(Key.EquipmentType), GetTypeHash(Key.SlotIndex));
}

/**
 * Entry wrapper for quick equipment data access.
 * Stores references to equipped item and its spawned actor (for weapons).
 * Provides helper methods for accessing fragment data without repeated lookups.
 */
USTRUCT()
struct INVENTORY_API FInv_EquippedSlotEntry
{
	GENERATED_BODY()

	FInv_EquippedSlotEntry() = default;

	FInv_EquippedSlotEntry(UInv_InventoryItem* InItem, AInv_WeaponActorBase* InActor = nullptr)
		: EquippedItem(InItem)
		, CachedEquipActor(InActor)
	{}

	/** The inventory item equipped in this slot */
	UPROPERTY()
	TWeakObjectPtr<UInv_InventoryItem> EquippedItem;

	/** Cached weapon actor reference (may be null for armor with mesh merge) */
	UPROPERTY()
	TWeakObjectPtr<AInv_WeaponActorBase> CachedEquipActor;

	/** Check if this entry has a valid item */
	bool IsValid() const
	{
		return EquippedItem.IsValid();
	}

	/** Check if this entry has a weapon actor */
	bool HasActor() const
	{
		return CachedEquipActor.IsValid();
	}

	/** Get the equipped item (may return nullptr) */
	UInv_InventoryItem* GetItem() const
	{
		return EquippedItem.Get();
	}

	/** Get the weapon actor (may return nullptr) */
	AInv_WeaponActorBase* GetActor() const
	{
		return CachedEquipActor.Get();
	}

	/**
	 * Get the equipment fragment from the equipped item.
	 * @return The equipment fragment, or nullptr if item invalid or has no fragment
	 */
	FInv_EquipmentFragment* GetFragment() const;

	/**
	 * Get attribute modifiers from the equipment fragment.
	 * @return Array of attribute modifiers, or empty array if none
	 */
	TArray<FInv_AttributeModifierFragment> GetAttributeModifiers() const;

	/** Clear all references */
	void Clear()
	{
		EquippedItem.Reset();
		CachedEquipActor.Reset();
	}
};
