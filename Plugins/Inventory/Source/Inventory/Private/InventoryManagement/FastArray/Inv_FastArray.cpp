#include "InventoryManagement/FastArray/Inv_FastArray.h"

#include "InventoryManagement/Components/Inv_InventoryComponent.h"
#include "Items/Inv_InventoryItem.h"
#include "Items/Components/Inv_ItemComponent.h"
#include "Items/Fragments/Inv_ItemDynamicFragment.h"

TArray<UInv_InventoryItem*> FInv_InventoryFastArray::GetAllItems() const
{
	TArray<UInv_InventoryItem*> Results;
	Results.Reserve(Entries.Num());
	for (const auto& Entry : Entries)
	{
		if (!IsValid(Entry.Item)) continue;
		Results.Add(Entry.Item);
	}
	return Results;
}

void FInv_InventoryFastArray::PreReplicatedRemove(const TArrayView<int32> RemovedIndices, int32 FinalSize)
{
	UInv_InventoryComponent* IC = Cast<UInv_InventoryComponent>(OwnerComponent);
	if (!IsValid(IC)) return;

	for (int32 Index : RemovedIndices)
	{
		IC->OnItemRemoved.Broadcast(Entries[Index].Item);
	}
}

void FInv_InventoryFastArray::PostReplicatedAdd(const TArrayView<int32> AddedIndices, int32 FinalSize)
{
	UInv_InventoryComponent* IC = Cast<UInv_InventoryComponent>(OwnerComponent);
	if (!IsValid(IC)) return;

	for (int32 Index : AddedIndices)
	{
		IC->OnItemAdded.Broadcast(Entries[Index].Item);
	}
}

UInv_InventoryItem* FInv_InventoryFastArray::AddEntry(UInv_ItemComponent* ItemComponent)
{
	check(OwnerComponent);
	AActor* OwningActor = OwnerComponent->GetOwner();
	check(OwningActor->HasAuthority());
	UInv_InventoryComponent* IC = Cast<UInv_InventoryComponent>(OwnerComponent);
	if (!IsValid(IC)) return nullptr;

	FInv_InventoryEntry& NewEntry = Entries.AddDefaulted_GetRef();

	// Take pre-created InventoryItem from ItemComponent if available (preserves timer state, etc.)
	if (ItemComponent->HasInventoryItem())
	{
		NewEntry.Item = ItemComponent->TakeInventoryItem();

		UE_LOG(LogTemp, Log, TEXT("FastArray::AddEntry - Took pre-created InventoryItem with %d dynamic fragments"),
			NewEntry.Item->GetDynamicFragments().Num());

		// Log timer state if present
		for (UInv_DynamicFragment* Frag : NewEntry.Item->GetDynamicFragments())
		{
			if (UInv_TimerFragment* Timer = Cast<UInv_TimerFragment>(Frag))
			{
				UE_LOG(LogTemp, Log, TEXT("  - TimerFragment: Remaining=%.2f, Duration=%.2f, Running=%d"),
					Timer->GetRemainingTime(), Timer->GetDuration(), Timer->IsRunning());
			}
		}

		// Re-outer to the inventory owner
		NewEntry.Item->Rename(nullptr, OwningActor);
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("FastArray::AddEntry - No pre-created InventoryItem, creating from manifest"));
		// Fallback: create new item from manifest (for items without ManifestFragments called)
		FInv_ItemManifest ManifestCopy = ItemComponent->GetItemManifest();
		NewEntry.Item = ManifestCopy.Manifest(OwningActor);
	}

	IC->AddRepSubObj(NewEntry.Item);
	MarkItemDirty(NewEntry);

	return NewEntry.Item;
}

UInv_InventoryItem* FInv_InventoryFastArray::AddEntry(UInv_InventoryItem* Item)
{
	check(OwnerComponent);
	AActor* OwningActor = OwnerComponent->GetOwner();
	check(OwningActor->HasAuthority());

	FInv_InventoryEntry& NewEntry = Entries.AddDefaulted_GetRef();
	NewEntry.Item = Item;

	MarkItemDirty(NewEntry);
	return Item;
}

void FInv_InventoryFastArray::RemoveEntry(UInv_InventoryItem* Item)
{
	for (auto EntryIt = Entries.CreateIterator(); EntryIt; ++EntryIt)
	{
		FInv_InventoryEntry& Entry = *EntryIt;
		if (Entry.Item == Item)
		{
			EntryIt.RemoveCurrent();
			MarkArrayDirty();
		}
	}
}

UInv_InventoryItem* FInv_InventoryFastArray::FindFirstItemByType(const FGameplayTag& ItemType)
{
	auto* FoundItem = Entries.FindByPredicate([Type = ItemType](const FInv_InventoryEntry& Entry)
	{
		return IsValid(Entry.Item) && Entry.Item->GetItemManifest().GetItemType().MatchesTagExact(Type);
	});
	return FoundItem ? FoundItem->Item : nullptr;
}

TArray<UInv_InventoryItem*> FInv_InventoryFastArray::FindAllItemsByType(const FGameplayTag& ItemType)
{
	TArray<UInv_InventoryItem*> Results;
	for (const FInv_InventoryEntry& Entry : Entries)
	{
		if (IsValid(Entry.Item) && Entry.Item->GetItemManifest().GetItemType().MatchesTagExact(ItemType))
		{
			Results.Add(Entry.Item);
		}
	}
	return Results;
}
