#include "Items/Manifest/Inv_ItemManifest.h"

#include "Items/Inv_InventoryItem.h"
#include "Items/Fragments/Inv_ItemDynamicFragmentDefinitions.h"
#include "Items/Fragments/Inv_ItemDynamicFragment.h"
#include "Items/Components/Inv_ItemComponent.h"
#include "Items/Fragments/Inv_ItemFragment.h"
#include "Items/Fragments/Inv_FragmentTags.h"
#include "ViewModels/Inv_ItemVM.h"
#include "Widgets/Composite/Inv_CompositeBase.h"

UInv_InventoryItem* FInv_ItemManifest::Manifest(UObject* NewOuter)
{
	UInv_InventoryItem* Item = NewObject<UInv_InventoryItem>(NewOuter, UInv_InventoryItem::StaticClass());
	Item->SetItemManifest(*this);

	FInv_ItemManifest& ItemManifest = Item->GetItemManifestMutable();

	// Process all fragments - both static and dynamic
	for (auto& Fragment : ItemManifest.GetFragmentsMutable())
	{
		if (!Fragment.IsValid()) continue;

		// Check if this is a dynamic fragment definition
		if (const FInv_DynamicFragmentDef* DynamicDef = Fragment.GetPtr<FInv_DynamicFragmentDef>())
		{
			// Create the UObject fragment and add to item
			UInv_DynamicFragment* DynamicFrag = DynamicDef->ManifestDynamic(Item);
			if (DynamicFrag)
			{
				DynamicFrag->OnManifest();
			}
		}
		else
		{
			// Static fragment - call Manifest() for initialization (e.g., randomization, setting PickupActorClass)
			Fragment.GetMutable().Manifest(ItemManifest);
		}
	}

	ClearFragments();

	return Item;
}

void FInv_ItemManifest::AssimilateInventoryFragments(UInv_CompositeBase* Composite) const
{
	const auto& InventoryItemFragments = GetAllFragmentsOfType<FInv_InventoryItemFragment>();
	for (const auto* Fragment : InventoryItemFragments)
	{
		Composite->ApplyFunction([Fragment](UInv_CompositeBase* Widget)
		{
			Fragment->Assimilate(Widget);
		});
	}
}

void FInv_ItemManifest::Assimilate(UInv_ItemVM* ItemVM) const
{
	if (!ItemVM)
	{
		return;
	}

	const auto& InventoryItemFragments = GetAllFragmentsOfType<FInv_InventoryItemFragment>();
	for (const auto* Fragment : InventoryItemFragments)
	{
		Fragment->CreateFragmentVM(ItemVM, ItemVM);
	}
}

void FInv_ItemManifest::SpawnPickupActor(const UObject* WorldContextObject, const FVector& SpawnLocation, const FRotator& SpawnRotation)
{
	if (!PickupActorClass || !IsValid(WorldContextObject)) return;

	AActor* SpawnedActor = WorldContextObject->GetWorld()->SpawnActor<AActor>(PickupActorClass, SpawnLocation, SpawnRotation);
	if (!IsValid(SpawnedActor)) return;

	UInv_ItemComponent* ItemComp = SpawnedActor->FindComponentByClass<UInv_ItemComponent>();
	check(ItemComp);

	ItemComp->InitItemManifest(*this);
}

void FInv_ItemManifest::ClearFragments()
{
	for (auto& Fragment : Fragments)
	{
		Fragment.Reset();
	}
	Fragments.Empty();
}

FText FInv_ItemManifest::GetDisplayName() const
{
	if (ItemName.IsNone())
	{
		return FText::GetEmpty();
	}

	const FString NameStr = ItemName.ToString();
	FString Result;
	Result.Reserve(NameStr.Len() + 10); // Reserve extra space for added spaces

	for (int32 i = 0; i < NameStr.Len(); ++i)
	{
		const TCHAR Char = NameStr[i];

		// Replace underscores with spaces
		if (Char == TEXT('_'))
		{
			Result.AppendChar(TEXT(' '));
		}
		// Add space before uppercase letters (except at the start or after a space/underscore)
		else if (FChar::IsUpper(Char) && i > 0)
		{
			const TCHAR PrevChar = NameStr[i - 1];
			// Don't add space if previous char was already a space, underscore, or uppercase
			if (PrevChar != TEXT(' ') && PrevChar != TEXT('_') && !FChar::IsUpper(PrevChar))
			{
				Result.AppendChar(TEXT(' '));
			}
			Result.AppendChar(Char);
		}
		else
		{
			Result.AppendChar(Char);
		}
	}

	return FText::FromString(Result);
}

bool FInv_ItemManifest::HasSameIdentity(const FInv_ItemManifest& Other) const
{
	// Items with name overrides are unique and cannot stack with anything
	if (HasNameOverride() || Other.HasNameOverride())
	{
		return false;
	}

	// Check item type AND item name match
	return ItemType.MatchesTagExact(Other.ItemType) && ItemName == Other.ItemName;
}

bool FInv_ItemManifest::HasNameOverride() const
{
	// Check if there's a TextFragment with the ItemNameFragment tag
	const FInv_TextFragment* NameOverride = GetFragmentOfTypeWithTag<FInv_TextFragment>(FragmentTags::ItemNameFragment);
	return NameOverride != nullptr;
}

