#include "Items/Inv_InventoryItem.h"

#include "Items/Fragments/Inv_ItemFragment.h"
#include "Items/Fragments/Inv_ItemDynamicFragment.h"
#include "ViewModels/Inv_ItemVM.h"
#include "Net/UnrealNetwork.h"

DEFINE_LOG_CATEGORY_STATIC(LogInvInventoryItem, Log, All);

void UInv_InventoryItem::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	UObject::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ThisClass, ItemManifest);
	DOREPLIFETIME(ThisClass, TotalStackCount);
	DOREPLIFETIME(ThisClass, GridIndex);
	DOREPLIFETIME(ThisClass, GridCategory);
	DOREPLIFETIME(ThisClass, DynamicFragments);
}

// Static empty manifest for safe return when ItemManifest is invalid
static FInv_ItemManifest GEmptyManifest;

void UInv_InventoryItem::SetItemManifest(const FInv_ItemManifest& Manifest)
{
	ItemManifest = FInstancedStruct::Make<FInv_ItemManifest>(Manifest);
}

const FInv_ItemManifest& UInv_InventoryItem::GetItemManifest() const
{
	if (!ItemManifest.IsValid())
	{
		UE_LOG(LogInvInventoryItem, Warning, TEXT("GetItemManifest called on item with invalid manifest: %s"), *GetName());
		return GEmptyManifest;
	}
	return ItemManifest.Get<FInv_ItemManifest>();
}

FInv_ItemManifest& UInv_InventoryItem::GetItemManifestMutable()
{
	if (!ItemManifest.IsValid())
	{
		UE_LOG(LogInvInventoryItem, Warning, TEXT("GetItemManifestMutable called on item with invalid manifest: %s, initializing empty"), *GetName());
		ItemManifest = FInstancedStruct::Make<FInv_ItemManifest>();
	}
	return ItemManifest.GetMutable<FInv_ItemManifest>();
}

bool UInv_InventoryItem::IsStackable() const
{
	const FInv_StackableFragment* Stackable = GetItemManifest().GetFragmentOfType<FInv_StackableFragment>();
	return Stackable != nullptr;
}

bool UInv_InventoryItem::IsConsumable() const
{
	const FInv_ConsumableFragment* Consumable = GetItemManifest().GetFragmentOfType<FInv_ConsumableFragment>();
	return Consumable != nullptr;
}

UInv_ItemVM* UInv_InventoryItem::GetOrCreateViewModel(UObject* Outer)
{
	// Return cached if already created
	if (CachedItemVM)
	{
		return CachedItemVM;
	}

	// Create new ItemVM
	CachedItemVM = NewObject<UInv_ItemVM>(Outer ? Outer : this);

	// Initialize from this item - this extracts fragment data AND creates FragmentVMs via Assimilate
	CachedItemVM->InitializeFromItem(this);

	UE_LOG(LogInvInventoryItem, Log, TEXT("Created ItemVM for item: %s"), *GetItemManifest().GetItemType().ToString());

	return CachedItemVM;
}

void UInv_InventoryItem::AddDynamicFragment(UInv_DynamicFragment* Fragment)
{
	if (Fragment)
	{
		DynamicFragments.Add(Fragment);
		UE_LOG(LogInvInventoryItem, Log, TEXT("Added dynamic fragment [%s] to item %s. Total dynamic fragments: %d"),
			*Fragment->GetClass()->GetName(), *GetItemManifest().GetItemType().ToString(), DynamicFragments.Num());
	}
}

void UInv_InventoryItem::CopyDynamicFragmentStateFrom(const UInv_InventoryItem* SourceItem)
{
	if (!IsValid(SourceItem))
	{
		return;
	}

	const TArray<TObjectPtr<UInv_DynamicFragment>>& SourceFragments = SourceItem->GetDynamicFragments();

	// For each of our dynamic fragments, find matching source fragment by class and copy state
	for (UInv_DynamicFragment* MyFragment : DynamicFragments)
	{
		if (!MyFragment)
		{
			continue;
		}

		// Find source fragment of same class
		for (const TObjectPtr<UInv_DynamicFragment>& SourceFragment : SourceFragments)
		{
			if (SourceFragment && SourceFragment->GetClass() == MyFragment->GetClass())
			{
				// Also verify fragment tags match (in case of multiple fragments of same class)
				if (SourceFragment->GetFragmentTag() == MyFragment->GetFragmentTag())
				{
					MyFragment->CopyRuntimeStateFrom(SourceFragment);
					UE_LOG(LogInvInventoryItem, Log, TEXT("Copied dynamic fragment state for [%s] (Tag: %s)"),
						*MyFragment->GetClass()->GetName(), *MyFragment->GetFragmentTag().ToString());
					break;
				}
			}
		}
	}
}
