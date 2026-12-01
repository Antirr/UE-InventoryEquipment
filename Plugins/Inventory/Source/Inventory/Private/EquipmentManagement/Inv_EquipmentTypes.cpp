#include "EquipmentManagement/Inv_EquipmentTypes.h"
#include "Items/Inv_InventoryItem.h"
#include "Items/Fragments/Inv_ItemFragment.h"

FInv_EquipmentFragment* FInv_EquippedSlotEntry::GetFragment() const
{
	if (!EquippedItem.IsValid())
	{
		return nullptr;
	}

	FInv_ItemManifest& Manifest = EquippedItem->GetItemManifestMutable();
	return Manifest.GetFragmentOfTypeMutable<FInv_EquipmentFragment>();
}

TArray<FInv_AttributeModifierFragment> FInv_EquippedSlotEntry::GetAttributeModifiers() const
{
	TArray<FInv_AttributeModifierFragment> Result;

	if (const FInv_EquipmentFragment* Fragment = GetFragment())
	{
		// Use the public getter from FInv_EquipmentFragment
		const TArray<TInstancedStruct<FInv_AttributeModifierFragment>>& ModArray = Fragment->GetAttributeModifiers();
		for (const TInstancedStruct<FInv_AttributeModifierFragment>& ModStruct : ModArray)
		{
			if (const FInv_AttributeModifierFragment* Mod = ModStruct.GetPtr<FInv_AttributeModifierFragment>())
			{
				Result.Add(*Mod);
			}
		}
	}

	return Result;
}
