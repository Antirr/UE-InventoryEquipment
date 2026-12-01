#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Types/Inv_GridTypes.h"
#include "StructUtils/InstancedStruct.h"

#include "Inv_ItemManifest.generated.h"

/**
* The Item Manifest Contains all of the neccessary data
* for creating a new Inventory Item
*/

class UInv_CompositeBase;
class UInv_InventoryItem;
class UInv_ItemVM;
struct FInv_ItemFragment;
struct FInv_InventoryItemFragment;

USTRUCT(BlueprintType)
struct INVENTORY_API FInv_ItemManifest
{
	GENERATED_BODY()

public:
	/** Manifest into an InventoryItem, creating new dynamic fragments from Defs */
	UInv_InventoryItem* Manifest(UObject* NewOuter);

	FGameplayTag GetItemType() const { return ItemType; }

	/** Get the item's unique name (from DataTable RowName) */
	FName GetItemName() const { return ItemName; }

	/**
	 * Get the item's display name - converts RowName to readable format.
	 * Replaces underscores with spaces and adds spaces before uppercase letters.
	 * Example: "HealthPotion" -> "Health Potion", "Health_Potion" -> "Health Potion"
	 */
	FText GetDisplayName() const;

	/** Set the item name (typically called when loading from DataTable) */
	void SetItemName(FName InItemName) { ItemName = InItemName; }

	/**
	 * Check if this item has the same base identity as another for stacking purposes.
	 * Items with TextFragment overriding the name are considered unique and won't stack.
	 * @return true if items can potentially stack together (same type and name, no name override)
	 */
	bool HasSameIdentity(const FInv_ItemManifest& Other) const;

	/** Check if this item has a custom name override (TextFragment with ItemName tag) */
	bool HasNameOverride() const;
	const TArray<TInstancedStruct<FInv_ItemFragment>>& GetFragments() const { return Fragments; }
	TArray<TInstancedStruct<FInv_ItemFragment>>& GetFragmentsMutable() { return Fragments; }
	void AssimilateInventoryFragments(UInv_CompositeBase* Composite) const;

	/**
	 * Assimilate this manifest into an ItemVM, creating FragmentVMs.
	 * Each display fragment creates its corresponding FragmentVM (TextVM, ImageVM, etc.)
	 * and adds it to the ItemVM's FragmentVMs array.
	 * @param ItemVM The ItemVM to populate with fragment VMs
	 */
	void Assimilate(UInv_ItemVM* ItemVM) const;

	template<typename T> requires std::derived_from<T, FInv_ItemFragment>
	const T* GetFragmentOfTypeWithTag(const FGameplayTag& FragmentTag) const;
	
	template<typename T> requires std::derived_from<T, FInv_ItemFragment>
	const T* GetFragmentOfType() const;

	template<typename T> requires std::derived_from<T, FInv_ItemFragment>
	T* GetFragmentOfTypeMutable();

	template<typename T> requires std::derived_from<T, FInv_ItemFragment>
	TArray<const T*> GetAllFragmentsOfType() const;

	void SpawnPickupActor(const UObject* WorldContextObject, const FVector& SpawnLocation, const FRotator& SpawnRotation);

	/** Set the pickup actor class (called by MeshFragment during Manifest) */
	void SetPickupActorClass(TSubclassOf<AActor> InClass) { PickupActorClass = InClass; }

	/** Get the pickup actor class for spawning dropped items */
	TSubclassOf<AActor> GetPickupActorClass() const { return PickupActorClass; }

private:
	/**
	 * The unique item name, auto-populated from DataTable RowName.
	 * Used for display and stacking identity checks.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory", meta = (AllowPrivateAccess = "true"))
	FName ItemName;

	/**
	 * All fragments for this item - both static struct fragments and dynamic fragment definitions.
	 * Dynamic fragments (FInv_DynamicFragment and derived) will create UObjects at manifest time.
	 */
	UPROPERTY(EditAnywhere, meta = (ExcludeBaseStruct), Category = "Inventory")
	TArray<TInstancedStruct<FInv_ItemFragment>> Fragments;

	UPROPERTY(EditAnywhere, meta=(Categories = "Inventory.Item"), Category = "Inventory")
	FGameplayTag ItemType;

	/** Cached pickup actor class - set by MeshFragment::Manifest(), not editable */
	UPROPERTY(Transient)
	TSubclassOf<AActor> PickupActorClass;

	void ClearFragments();
};

template<typename T>
requires std::derived_from<T, FInv_ItemFragment>
const T* FInv_ItemManifest::GetFragmentOfTypeWithTag(const FGameplayTag& FragmentTag) const
{
	for (const TInstancedStruct<FInv_ItemFragment>& Fragment : Fragments)
	{
		if (const T* FragmentPtr = Fragment.GetPtr<T>())
		{
			if (!FragmentPtr->GetFragmentTag().MatchesTag(FragmentTag)) continue;
			return FragmentPtr;
		}
	}
	return nullptr;
}

template <typename T>
requires std::derived_from<T, FInv_ItemFragment>
const T* FInv_ItemManifest::GetFragmentOfType() const
{
	for (const TInstancedStruct<FInv_ItemFragment>& Fragment : Fragments)
	{
		if (const T* FragmentPtr = Fragment.GetPtr<T>())
		{
			return FragmentPtr;
		}
	}
	return nullptr;
}

template <typename T>
requires std::derived_from<T, FInv_ItemFragment>
T* FInv_ItemManifest::GetFragmentOfTypeMutable()
{
	for (TInstancedStruct<FInv_ItemFragment>& Fragment : Fragments)
	{
		if (T* FragmentPtr = Fragment.GetMutablePtr<T>())
		{
			return FragmentPtr;
		}
	}
	return nullptr;
}

template <typename T> requires std::derived_from<T, FInv_ItemFragment>
TArray<const T*> FInv_ItemManifest::GetAllFragmentsOfType() const
{
	TArray<const T*> Result;
	for (const TInstancedStruct<FInv_ItemFragment>& Fragment : Fragments)
	{
		if (const T* FragmentPtr = Fragment.GetPtr<T>())
		{
			Result.Add(FragmentPtr);
		}
	}
	return Result;
}
