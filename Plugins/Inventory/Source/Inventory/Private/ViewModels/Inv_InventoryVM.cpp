#include "ViewModels/Inv_InventoryVM.h"
#include "ViewModels/Inv_ItemVM.h"
#include "ViewModels/Inv_ItemContainerVM.h"
#include "InventoryManagement/Components/Inv_InventoryComponent.h"
#include "Items/Inv_InventoryItem.h"

void UInv_InventoryVM::InitializeWithComponent(UInv_InventoryComponent* InInventoryComponent)
{
	if (!InInventoryComponent)
	{
		return;
	}

	InventoryComponent = InInventoryComponent;
	Initialize(InInventoryComponent);

	BindToComponent();
}

void UInv_InventoryVM::InitializeContainer(int32 Rows, int32 Columns)
{
	UE_LOG(LogTemp, Warning, TEXT("InventoryVM::InitializeContainer called - Rows: %d, Columns: %d"), Rows, Columns);

	// Create single container for all items
	ItemContainer = NewObject<UInv_ItemContainerVM>(this);
	ItemContainer->GridColumns = Columns;
	ItemContainer->InitializeSlots(Rows * Columns);

	UE_LOG(LogTemp, Warning, TEXT("  Created ItemContainer with %d slots"), Rows * Columns);
}

void UInv_InventoryVM::Deinitialize()
{
	UnbindFromComponent();

	// Clean up container
	if (ItemContainer)
	{
		ItemContainer->Deinitialize();
		ItemContainer = nullptr;
	}

	Super::Deinitialize();
}

// ============================================
// ItemVM Management (called by InventoryComponent)
// ============================================

void UInv_InventoryVM::AddItemVM(UInv_ItemVM* ItemVM)
{
	UE_LOG(LogTemp, Warning, TEXT("InventoryVM::AddItemVM called - ItemVM: %s, ItemContainer: %s"),
		ItemVM ? TEXT("Valid") : TEXT("NULL"),
		ItemContainer ? TEXT("Valid") : TEXT("NULL"));

	if (!ItemVM || !ItemContainer)
	{
		UE_LOG(LogTemp, Error, TEXT("  FAILED - ItemVM or ItemContainer is null"));
		return;
	}

	UE_LOG(LogTemp, Warning, TEXT("  ItemVM GridSize: %dx%d, GridColumns: %d, ExistingSlotIndex: %d"),
		ItemVM->GridSize.X, ItemVM->GridSize.Y, ItemContainer->GridColumns, ItemVM->SlotIndex);

	// Use the item's existing SlotIndex (from InventoryItem.GridIndex) if valid
	// Only find a new slot if the item doesn't have a position yet
	int32 SlotIndex = ItemVM->SlotIndex;
	if (SlotIndex == INDEX_NONE)
	{
		SlotIndex = ItemContainer->FindFirstAvailableSlotForSize(ItemVM->GridSize);
		UE_LOG(LogTemp, Warning, TEXT("  Item had no slot, FindFirstAvailableSlotForSize returned: %d"), SlotIndex);
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("  Using existing SlotIndex from InventoryItem: %d"), SlotIndex);
	}

	if (SlotIndex != INDEX_NONE)
	{
		// Place item (handles both single and multi-slot items)
		ItemContainer->AddItem(ItemVM, SlotIndex);
		UE_LOG(LogTemp, Warning, TEXT("  SUCCESS - Placed item at slot %d, TotalItems now: %d"),
			SlotIndex, ItemContainer->GetAllItems().Num());

		UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetTotalItemCount);
		UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(IsEmpty);
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("  FAILED - No available slot found"));
	}
}

void UInv_InventoryVM::RemoveItemVM(UInv_ItemVM* ItemVM)
{
	if (!ItemVM || !ItemContainer)
	{
		return;
	}

	ItemContainer->RemoveItem(ItemVM);

	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetTotalItemCount);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(IsEmpty);
}

// ============================================
// FieldNotify Getters
// ============================================

int32 UInv_InventoryVM::GetTotalItemCount() const
{
	if (ItemContainer)
	{
		return ItemContainer->GetAllItems().Num();
	}
	return 0;
}

bool UInv_InventoryVM::IsEmpty() const
{
	return GetTotalItemCount() == 0;
}

// ============================================
// Item Queries
// ============================================

TArray<UInv_ItemVM*> UInv_InventoryVM::GetItemsMatchingCategory(const FGameplayTag& CategoryTag) const
{
	TArray<UInv_ItemVM*> Result;
	if (!ItemContainer)
	{
		return Result;
	}

	for (UInv_ItemVM* ItemVM : ItemContainer->GetAllItems())
	{
		if (ItemVM && ItemVM->CategoryTag.IsValid() && ItemVM->CategoryTag.MatchesTag(CategoryTag))
		{
			Result.Add(ItemVM);
		}
	}
	return Result;
}

UInv_ItemVM* UInv_InventoryVM::FindViewModelForItem(UInv_InventoryItem* Item) const
{
	if (!Item || !ItemContainer)
	{
		return nullptr;
	}

	return ItemContainer->FindItemVM(Item);
}

UInv_InventoryComponent* UInv_InventoryVM::GetInventoryComponent() const
{
	return InventoryComponent.Get();
}

// ============================================
// Delegate Binding
// ============================================

void UInv_InventoryVM::BindToComponent()
{
	if (UInv_InventoryComponent* InvComp = InventoryComponent.Get())
	{
		// Only bind to update delegates - InventoryComponent handles item add/remove
		InvComp->OnStackChange.AddDynamic(this, &UInv_InventoryVM::OnStackChanged);
		// Note: Equipment delegates moved to EquipmentComponent - EquipSlotVMs handle equip/unequip via EquipmentComponent
	}
}

void UInv_InventoryVM::UnbindFromComponent()
{
	if (UInv_InventoryComponent* InvComp = InventoryComponent.Get())
	{
		InvComp->OnStackChange.RemoveDynamic(this, &UInv_InventoryVM::OnStackChanged);
	}
}

// ============================================
// Delegate Handlers (for updating existing ItemVMs)
// ============================================

void UInv_InventoryVM::OnStackChanged(const FInv_SlotAvailabilityResult& Result)
{
	if (UInv_InventoryItem* Item = Result.Item)
	{
		// Get cached ItemVM from the item and refresh it
		if (UInv_ItemVM* ItemVM = Item->GetItemVM())
		{
			ItemVM->RefreshFromSource();
		}
	}
}
