#include "ViewModels/Inv_ItemContainerVM.h"
#include "ViewModels/Inv_GridSlotVM.h"
#include "ViewModels/Inv_ItemVM.h"
#include "Items/Inv_InventoryItem.h"

void UInv_ItemContainerVM::Deinitialize()
{
	// Clean up all ItemVMs
	for (TObjectPtr<UInv_ItemVM>& Item : Items)
	{
		if (Item)
		{
			Item->Deinitialize();
		}
	}
	Items.Empty();
	ItemToViewModelMap.Empty();

	// Clear occupancy cache
	OccupiedSlotIndices.Empty();

	// Clean up SlotVMs
	Slots.Empty();

	Super::Deinitialize();
}

void UInv_ItemContainerVM::InitializeSlots(int32 InSlotCount)
{
	// Clear existing slots
	Slots.Empty();
	Slots.Reserve(InSlotCount);

	// Create slot ViewModels with this container as the owner
	for (int32 i = 0; i < InSlotCount; ++i)
	{
		UInv_GridSlotVM* SlotVM = NewObject<UInv_GridSlotVM>(this);
		SlotVM->InitializeSlot(i, this);
		Slots.Add(SlotVM);
	}

	// Recompute occupancy to update slot states
	RecomputeOccupancy();

	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(Slots);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetSlotCount);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetOccupiedSlotCount);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetEmptySlotCount);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(HasItems);
}

void UInv_ItemContainerVM::ExpandSlots(int32 NewSlotCount)
{
	if (NewSlotCount <= Slots.Num())
	{
		return;
	}

	int32 OldCount = Slots.Num();
	Slots.Reserve(NewSlotCount);

	for (int32 i = OldCount; i < NewSlotCount; ++i)
	{
		UInv_GridSlotVM* SlotVM = NewObject<UInv_GridSlotVM>(this);
		SlotVM->InitializeSlot(i, this);
		Slots.Add(SlotVM);
	}

	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(Slots);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetSlotCount);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetEmptySlotCount);
}

int32 UInv_ItemContainerVM::GetSlotCount() const
{
	return Slots.Num();
}

int32 UInv_ItemContainerVM::GetOccupiedSlotCount() const
{
	return OccupiedSlotIndices.Num();
}

int32 UInv_ItemContainerVM::GetEmptySlotCount() const
{
	return GetSlotCount() - GetOccupiedSlotCount();
}

bool UInv_ItemContainerVM::HasItems() const
{
	return Items.Num() > 0;
}

UInv_GridSlotVM* UInv_ItemContainerVM::GetSlotAt(int32 Index) const
{
	if (Slots.IsValidIndex(Index))
	{
		return Slots[Index];
	}
	return nullptr;
}

int32 UInv_ItemContainerVM::FindFirstAvailableSlot() const
{
	for (int32 i = 0; i < Slots.Num(); ++i)
	{
		if (!IsSlotOccupied(i))
		{
			return i;
		}
	}
	return INDEX_NONE;
}

int32 UInv_ItemContainerVM::FindFirstAvailableSlotForSize(const FIntPoint& ItemSize) const
{
	// For 1x1 items, just find any empty slot
	if (ItemSize.X == 1 && ItemSize.Y == 1)
	{
		return FindFirstAvailableSlot();
	}

	// For multi-slot items, check each potential origin position
	int32 TotalSlots = Slots.Num();
	int32 GridRows = (TotalSlots + GridColumns - 1) / GridColumns;

	for (int32 Row = 0; Row <= GridRows - ItemSize.Y; ++Row)
	{
		for (int32 Col = 0; Col <= GridColumns - ItemSize.X; ++Col)
		{
			int32 OriginIndex = Row * GridColumns + Col;
			TArray<int32> RequiredSlots = GetSlotIndicesForItem(OriginIndex, ItemSize);

			if (AreSlotsAvailable(RequiredSlots))
			{
				return OriginIndex;
			}
		}
	}

	return INDEX_NONE;
}

// ============================================
// Occupancy Cache
// ============================================

bool UInv_ItemContainerVM::IsSlotOccupied(int32 SlotIndex) const
{
	// Check the slot's OccupyingItem directly - this is the source of truth
	// For filtered items, OccupyingItem is null, so slot is considered unoccupied
	if (UInv_GridSlotVM* Slot = GetSlotAt(SlotIndex))
	{
		// For multi-slot items, OccupyingItem is set on all cells.
		// But if only origin has OccupyingItem, secondary cells have OriginSlotIndex set.
		if (Slot->HasDisplayedItem())
		{
			return true;
		}
		// Check if this is a secondary cell of a multi-slot item (has valid OriginSlotIndex pointing elsewhere)
		if (Slot->OriginSlotIndex != INDEX_NONE && Slot->OriginSlotIndex != SlotIndex)
		{
			// Check if the origin slot has an item
			if (UInv_GridSlotVM* OriginSlot = GetSlotAt(Slot->OriginSlotIndex))
			{
				return OriginSlot->HasDisplayedItem();
			}
		}
	}
	return false;
}

UInv_ItemVM* UInv_ItemContainerVM::GetItemAtSlot(int32 SlotIndex) const
{
	if (UInv_GridSlotVM* Slot = GetSlotAt(SlotIndex))
	{
		return Slot->GetOccupyingItem();
	}
	return nullptr;
}

int32 UInv_ItemContainerVM::GetOriginSlotForIndex(int32 SlotIndex) const
{
	if (UInv_GridSlotVM* Slot = GetSlotAt(SlotIndex))
	{
		// If slot has origin set, return it; otherwise return INDEX_NONE
		if (Slot->HasDisplayedItem())
		{
			return Slot->OriginSlotIndex;
		}
	}
	return INDEX_NONE;
}

bool UInv_ItemContainerVM::IsOriginSlot(int32 SlotIndex) const
{
	// A slot is an origin if it's occupied and its origin is itself
	if (!IsSlotOccupied(SlotIndex))
	{
		return false;
	}
	return GetOriginSlotForIndex(SlotIndex) == SlotIndex;
}

void UInv_ItemContainerVM::RecomputeOccupancy()
{
	// Clear existing cache and slot visual occupancy
	OccupiedSlotIndices.Empty();

	// Clear all slots first
	for (const TObjectPtr<UInv_GridSlotVM>& Slot : Slots)
	{
		if (Slot)
		{
			Slot->ClearOccupancy();
		}
	}

	// Two passes: First track ALL items for placement validation,
	// then only set OccupyingItem for visible items
	for (const TObjectPtr<UInv_ItemVM>& Item : Items)
	{
		if (!Item || Item->SlotIndex == INDEX_NONE)
		{
			continue;
		}

		int32 OriginIndex = Item->SlotIndex;
		FIntPoint ItemSize = Item->GridSize;
		bool bPassesFilter = PassesDisplayFilters(Item);

		// Get all slot indices this item occupies
		TArray<int32> SlotIndices = GetSlotIndicesForItem(OriginIndex, ItemSize);

		for (int32 SlotIdx : SlotIndices)
		{
			if (Slots.IsValidIndex(SlotIdx))
			{
				// Only add to occupancy cache for items that pass the display filter
				// Filtered items should not block placement in their slots
				if (bPassesFilter)
				{
					OccupiedSlotIndices.Add(SlotIdx);

					if (UInv_GridSlotVM* Slot = Slots[SlotIdx])
					{
						Slot->OccupyingItem = Item;
						Slot->OriginSlotIndex = OriginIndex;
						Slot->SetSlotState(EInv_GridSlotState::Occupied);
					}
				}
				// Filtered items: slot stays Unoccupied with no OccupyingItem
				// and is NOT in OccupiedSlotIndices, allowing placement
			}
		}
	}

	// Rebuild display indices
	RebuildDisplayIndices();

	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetOccupiedSlotCount);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetEmptySlotCount);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(HasItems);
}

void UInv_ItemContainerVM::HighlightItemSlots(int32 OriginSlotIndex, bool bHighlight)
{
	// Get the origin slot to find the item
	UInv_GridSlotVM* OriginSlot = GetSlotAt(OriginSlotIndex);
	if (!OriginSlot)
	{
		return;
	}

	// Get the item occupying this slot
	UInv_ItemVM* Item = OriginSlot->GetOccupyingItem();
	if (!Item)
	{
		return;
	}

	// Only highlight items that pass the current display filter
	// Items that are filtered out should not respond to hover
	bool bPassesFilter = PassesDisplayFilters(Item);
	if (!bPassesFilter)
	{
		return;
	}

	// Get the item's grid size and compute all slot indices it occupies
	FIntPoint ItemSize = Item->GridSize;
	TArray<int32> SlotIndices = GetSlotIndicesForItem(OriginSlotIndex, ItemSize);

	// Set state on all slots - Selected when highlighting, Occupied when unhighlighting
	EInv_GridSlotState NewState = bHighlight ? EInv_GridSlotState::Selected : EInv_GridSlotState::Occupied;

	for (int32 SlotIdx : SlotIndices)
	{
		if (UInv_GridSlotVM* Slot = GetSlotAt(SlotIdx))
		{
			Slot->SetSlotState(NewState);
		}
	}
}

void UInv_ItemContainerVM::ClearItemSlotVisuals(int32 OriginSlotIndex, const FIntPoint& ItemSize)
{
	TArray<int32> SlotIndices = GetSlotIndicesForItem(OriginSlotIndex, ItemSize);

	for (int32 SlotIdx : SlotIndices)
	{
		if (UInv_GridSlotVM* Slot = GetSlotAt(SlotIdx))
		{
			// Clear occupancy reference so HasDisplayedItem() returns false
			// This prevents OnSlotUnfocused from restoring to Occupied state
			Slot->ClearOccupancy();
			// Set visual state to Unoccupied - item is now being dragged
			Slot->SetSlotState(EInv_GridSlotState::Unoccupied);
		}
	}
}

// ============================================
// Item Placement
// ============================================

bool UInv_ItemContainerVM::AddItem(UInv_ItemVM* Item, int32 SlotIndex)
{
	if (!Item)
	{
		UE_LOG(LogTemp, Warning, TEXT("AddItem: Item is null"));
		return false;
	}

	// Check if slot exists
	if (!Slots.IsValidIndex(SlotIndex))
	{
		UE_LOG(LogTemp, Warning, TEXT("AddItem: Slot %d does not exist (TotalSlots: %d)"), SlotIndex, Slots.Num());
		return false;
	}

	// NOTE: We don't check AreSlotsAvailable here because:
	// 1. Server is authoritative on slot placement and has already validated
	// 2. Per-category slot spaces mean different categories can share the same slot index
	// 3. Display filter + RecomputeOccupancy handles visual slot occupancy correctly

	// Add to Items array if not already present
	if (!Items.Contains(Item))
	{
		Items.Add(Item);
	}

	// Update item's slot index
	Item->UpdateSlotIndex(SlotIndex);

	// Register in lookup map
	if (UInv_InventoryItem* SourceItem = Item->GetInventoryItem())
	{
		ItemToViewModelMap.Add(SourceItem, Item);
	}

	// Recompute occupancy and rebuild display indices
	RecomputeOccupancy();
	RebuildDisplayIndices();

	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(Items);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetItemCount);

	return true;
}

void UInv_ItemContainerVM::RemoveItem(UInv_ItemVM* Item)
{
	if (!Item)
	{
		UE_LOG(LogTemp, Warning, TEXT("RemoveItem: Item is null"));
		return;
	}

	// Remove from Items array
	int32 RemovedCount = Items.Remove(Item);

	if (RemovedCount > 0)
	{
		UE_LOG(LogTemp, Log, TEXT("RemoveItem: Removed '%s' from container"), *Item->GetDisplayName().ToString());

		// Remove from lookup map
		if (UInv_InventoryItem* SourceItem = Item->GetInventoryItem())
		{
			ItemToViewModelMap.Remove(SourceItem);
		}

		// Clear the item's slot index
		Item->UpdateSlotIndex(INDEX_NONE);

		// Recompute occupancy and rebuild display indices
		RecomputeOccupancy();
		RebuildDisplayIndices();

		UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(Items);
		UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetItemCount);
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("RemoveItem: Item '%s' was not found in container"), *Item->GetDisplayName().ToString());
	}
}

bool UInv_ItemContainerVM::MoveItem(UInv_ItemVM* Item, int32 NewSlotIndex)
{
	if (!Item)
	{
		return false;
	}

	if (!Items.Contains(Item))
	{
		UE_LOG(LogTemp, Warning, TEXT("MoveItem: Item '%s' is not in this container"), *Item->GetDisplayName().ToString());
		return false;
	}

	if (!Slots.IsValidIndex(NewSlotIndex))
	{
		return false;
	}

	// Get required slots for new position
	TArray<int32> RequiredSlots = GetSlotIndicesForItem(NewSlotIndex, Item->GridSize);

	// Check if all required slots are available (excluding current item's slots)
	if (!AreSlotsAvailableExcluding(RequiredSlots, Item))
	{
		return false;
	}

	// Update item's slot index
	Item->UpdateSlotIndex(NewSlotIndex);

	// Recompute occupancy
	RecomputeOccupancy();

	return true;
}

void UInv_ItemContainerVM::ClearAllItems()
{
	for (TObjectPtr<UInv_ItemVM>& Item : Items)
	{
		if (Item)
		{
			Item->UpdateSlotIndex(INDEX_NONE);
		}
	}
	Items.Empty();
	ItemToViewModelMap.Empty();

	// Recompute occupancy (will clear the cache)
	RecomputeOccupancy();

	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(Items);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetItemCount);
}

// ============================================
// Item Queries
// ============================================

TArray<UInv_ItemVM*> UInv_ItemContainerVM::GetAllItems() const
{
	TArray<UInv_ItemVM*> Result;
	Result.Reserve(Items.Num());
	for (const TObjectPtr<UInv_ItemVM>& Item : Items)
	{
		if (Item)
		{
			Result.Add(Item);
		}
	}
	return Result;
}

int32 UInv_ItemContainerVM::GetItemCount() const
{
	return Items.Num();
}

bool UInv_ItemContainerVM::ContainsItem(UInv_ItemVM* Item) const
{
	return Items.Contains(Item);
}

UInv_ItemVM* UInv_ItemContainerVM::GetFirstItem() const
{
	if (Items.Num() > 0)
	{
		return Items[0];
	}
	return nullptr;
}

bool UInv_ItemContainerVM::AcceptsItemWithTag(const FGameplayTag& ItemCategoryTag) const
{
	// Empty filter tag = accept all items
	if (!CategoryTag.IsValid())
	{
		return true;
	}

	// Empty item tag = reject
	if (!ItemCategoryTag.IsValid())
	{
		return false;
	}

	// Use hierarchical matching: Inventory.Item.Weapon matches Inventory.Item.Weapon.Axe
	return ItemCategoryTag.MatchesTag(CategoryTag);
}

// ============================================
// Helpers
// ============================================

TArray<int32> UInv_ItemContainerVM::GetSlotIndicesForItem(int32 OriginIndex, const FIntPoint& ItemSize) const
{
	TArray<int32> Indices;
	Indices.Reserve(ItemSize.X * ItemSize.Y);

	int32 OriginRow = OriginIndex / GridColumns;
	int32 OriginCol = OriginIndex % GridColumns;

	for (int32 Row = 0; Row < ItemSize.Y; ++Row)
	{
		for (int32 Col = 0; Col < ItemSize.X; ++Col)
		{
			int32 SlotIndex = (OriginRow + Row) * GridColumns + (OriginCol + Col);
			Indices.Add(SlotIndex);
		}
	}

	return Indices;
}

bool UInv_ItemContainerVM::AreSlotsAvailable(const TArray<int32>& SlotIndices) const
{
	for (int32 Index : SlotIndices)
	{
		if (!Slots.IsValidIndex(Index))
		{
			return false;
		}
		if (IsSlotOccupied(Index))
		{
			return false;
		}
	}
	return true;
}

bool UInv_ItemContainerVM::AreSlotsAvailableExcluding(const TArray<int32>& SlotIndices, UInv_ItemVM* ExcludeItem) const
{
	for (int32 Index : SlotIndices)
	{
		if (!Slots.IsValidIndex(Index))
		{
			return false;
		}
		if (IsSlotOccupied(Index))
		{
			// Check if this slot is occupied by the excluded item
			UInv_ItemVM* OccupyingItem = GetItemAtSlot(Index);
			if (OccupyingItem != ExcludeItem)
			{
				return false;
			}
		}
	}
	return true;
}

// ============================================
// ItemVM Lifecycle
// ============================================

UInv_ItemVM* UInv_ItemContainerVM::CreateAndAddItem(UInv_InventoryItem* Item, int32 SlotIndex)
{
	if (!Item)
	{
		return nullptr;
	}

	// Check if we already have a ViewModel for this item
	if (TObjectPtr<UInv_ItemVM>* Existing = ItemToViewModelMap.Find(Item))
	{
		return *Existing;
	}

	// Create new ViewModel
	UInv_ItemVM* NewViewModel = NewObject<UInv_ItemVM>(this);
	NewViewModel->InitializeFromItem(Item);

	// Auto-place if no slot specified
	if (SlotIndex == INDEX_NONE)
	{
		SlotIndex = FindFirstAvailableSlotForSize(NewViewModel->GridSize);
	}

	// Add to container
	if (SlotIndex != INDEX_NONE)
	{
		AddItem(NewViewModel, SlotIndex);
	}
	else
	{
		// No slot available, but still track the item
		Items.Add(NewViewModel);
		ItemToViewModelMap.Add(Item, NewViewModel);
		UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(Items);
		UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetItemCount);
	}

	return NewViewModel;
}

void UInv_ItemContainerVM::RemoveAndDestroyItem(UInv_InventoryItem* Item)
{
	if (!Item)
	{
		return;
	}

	if (TObjectPtr<UInv_ItemVM>* Found = ItemToViewModelMap.Find(Item))
	{
		UInv_ItemVM* ViewModel = *Found;

		// Remove from container
		RemoveItem(ViewModel);

		// Clean up
		ViewModel->Deinitialize();
	}
}

UInv_ItemVM* UInv_ItemContainerVM::FindItemVM(UInv_InventoryItem* Item) const
{
	if (!Item)
	{
		return nullptr;
	}

	if (const TObjectPtr<UInv_ItemVM>* Found = ItemToViewModelMap.Find(Item))
	{
		return *Found;
	}

	return nullptr;
}

void UInv_ItemContainerVM::RefreshItem(UInv_InventoryItem* Item)
{
	if (UInv_ItemVM* ViewModel = FindItemVM(Item))
	{
		ViewModel->RefreshFromSource();
		// Position might have changed, recompute occupancy
		RecomputeOccupancy();
	}
}

// ============================================
// Display Layer Implementation
// ============================================

void UInv_ItemContainerVM::SetCategoryFilter(const FGameplayTag& InCategoryTag)
{
	if (DisplayCategoryFilter != InCategoryTag)
	{
		DisplayCategoryFilter = InCategoryTag;
		// RecomputeOccupancy updates visual states AND rebuilds display indices
		RecomputeOccupancy();
		UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(DisplayCategoryFilter);
	}
}

void UInv_ItemContainerVM::SetSearchFilter(const FString& InSearchText)
{
	if (SearchFilter != InSearchText)
	{
		SearchFilter = InSearchText;
		// RecomputeOccupancy updates visual states AND rebuilds display indices
		RecomputeOccupancy();
		UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(SearchFilter);
	}
}

void UInv_ItemContainerVM::SetSortMode(EInv_SortMode Mode, bool bAscending)
{
	if (SortMode != Mode || bSortAscending != bAscending)
	{
		SortMode = Mode;
		bSortAscending = bAscending;
		SortDisplayIndices();
		UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(SortMode);
		UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(bSortAscending);
		UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(DisplayIndices);
	}
}

void UInv_ItemContainerVM::ClearFilters()
{
	bool bNeedsRebuild = DisplayCategoryFilter.IsValid() || !SearchFilter.IsEmpty();

	DisplayCategoryFilter = FGameplayTag();
	SearchFilter.Empty();

	if (bNeedsRebuild)
	{
		// RecomputeOccupancy updates visual states AND rebuilds display indices
		RecomputeOccupancy();
		UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(DisplayCategoryFilter);
		UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(SearchFilter);
	}
}

TArray<UInv_GridSlotVM*> UInv_ItemContainerVM::GetDisplaySlots() const
{
	TArray<UInv_GridSlotVM*> Result;
	Result.Reserve(DisplayIndices.Num());

	for (int32 Index : DisplayIndices)
	{
		if (Slots.IsValidIndex(Index))
		{
			Result.Add(Slots[Index]);
		}
	}

	return Result;
}

TArray<UInv_ItemVM*> UInv_ItemContainerVM::GetDisplayItems() const
{
	TArray<UInv_ItemVM*> Result;
	TSet<UInv_ItemVM*> SeenItems;

	for (int32 Index : DisplayIndices)
	{
		if (UInv_ItemVM* Item = GetItemAtSlot(Index))
		{
			if (!SeenItems.Contains(Item))
			{
				SeenItems.Add(Item);
				Result.Add(Item);
			}
		}
	}

	return Result;
}

void UInv_ItemContainerVM::RebuildDisplayIndices()
{
	DisplayIndices.Reset();

	// In AutoFlow mode, show items in sorted order ignoring slot positions
	if (LayoutMode == EInv_LayoutMode::AutoFlow)
	{
		// Collect item indices that pass filters
		for (int32 i = 0; i < Items.Num(); ++i)
		{
			if (Items[i] && PassesDisplayFilters(Items[i]))
			{
				// Use index into Items array as display index
				DisplayIndices.Add(i);
			}
		}
	}
	else
	{
		// UseStoredPositions: use slot indices from occupancy cache
		// Only include origin slots (where items start)
		for (int32 i = 0; i < Slots.Num(); ++i)
		{
			if (!IsOriginSlot(i))
			{
				continue;
			}

			UInv_ItemVM* Item = GetItemAtSlot(i);
			if (Item && PassesDisplayFilters(Item))
			{
				DisplayIndices.Add(i);
			}
		}
	}

	// Sort the filtered indices
	SortDisplayIndices();

	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(DisplayIndices);
}

void UInv_ItemContainerVM::SortDisplayIndices()
{
	if (DisplayIndices.Num() <= 1)
	{
		return;
	}

	// Helper lambda to get item from index
	auto GetItemAt = [this](int32 Index) -> UInv_ItemVM*
	{
		if (LayoutMode == EInv_LayoutMode::AutoFlow)
		{
			// Index is into Items array
			if (Items.IsValidIndex(Index))
			{
				return Items[Index];
			}
		}
		else
		{
			// Index is slot index
			return GetItemAtSlot(Index);
		}
		return nullptr;
	};

	DisplayIndices.Sort([this, &GetItemAt](int32 A, int32 B)
	{
		UInv_ItemVM* ItemA = GetItemAt(A);
		UInv_ItemVM* ItemB = GetItemAt(B);

		if (!ItemA || !ItemB)
		{
			return ItemA != nullptr;  // Nulls go last
		}

		int32 CompareResult = 0;

		switch (SortMode)
		{
		case EInv_SortMode::Alphabetical:
		case EInv_SortMode::ReverseAlphabetical:
			CompareResult = ItemA->GetDisplayName().CompareTo(ItemB->GetDisplayName());
			if (SortMode == EInv_SortMode::ReverseAlphabetical)
			{
				CompareResult = -CompareResult;
			}
			break;

		case EInv_SortMode::Rarity:
			// Compare by rarity tag (lexicographically for now)
			CompareResult = ItemA->RarityTag.GetTagName().Compare(ItemB->RarityTag.GetTagName());
			break;

		case EInv_SortMode::Category:
			CompareResult = ItemA->CategoryTag.GetTagName().Compare(ItemB->CategoryTag.GetTagName());
			break;

		case EInv_SortMode::Recent:
			// Recent = reverse order of index (higher index = more recent)
			CompareResult = B - A;
			break;

		case EInv_SortMode::Default:
		default:
			// Default: Category -> Rarity -> A-Z
			CompareResult = ItemA->CategoryTag.GetTagName().Compare(ItemB->CategoryTag.GetTagName());
			if (CompareResult == 0)
			{
				CompareResult = ItemA->RarityTag.GetTagName().Compare(ItemB->RarityTag.GetTagName());
			}
			if (CompareResult == 0)
			{
				CompareResult = ItemA->GetDisplayName().CompareTo(ItemB->GetDisplayName());
			}
			break;
		}

		return bSortAscending ? (CompareResult < 0) : (CompareResult > 0);
	});
}

bool UInv_ItemContainerVM::PassesDisplayFilters(UInv_ItemVM* Item) const
{
	if (!Item)
	{
		return false;
	}

	// Check category filter
	if (DisplayCategoryFilter.IsValid())
	{
		if (!Item->CategoryTag.MatchesTag(DisplayCategoryFilter))
		{
			return false;
		}
	}

	// Check search filter
	if (!SearchFilter.IsEmpty())
	{
		FString DisplayName = Item->GetDisplayName().ToString();
		if (!DisplayName.Contains(SearchFilter, ESearchCase::IgnoreCase))
		{
			return false;
		}
	}

	return true;
}
