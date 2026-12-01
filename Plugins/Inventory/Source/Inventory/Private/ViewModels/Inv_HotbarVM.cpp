#include "ViewModels/Inv_HotbarVM.h"
#include "ViewModels/Inv_HotbarSlotVM.h"
#include "ViewModels/Inv_ItemVM.h"
#include "HotbarManagement/Components/Inv_HotbarComponent.h"
#include "Items/Inv_InventoryItem.h"

void UInv_HotbarVM::InitializeWithComponent(UInv_HotbarComponent* InHotbarComp)
{
	if (!InHotbarComp)
	{
		return;
	}

	HotbarComponent = InHotbarComp;

	// Create slot VMs
	CreateSlotViewModels();

	// Bind to component
	BindToComponent();

	// Set initial selection
	SelectedSlotIndex = HotbarComponent->GetSelectedSlotIndex();
	UpdateSlotSelectionStates();
}

void UInv_HotbarVM::Deinitialize()
{
	UnbindFromComponent();
	DestroySlotViewModels();
	HotbarComponent.Reset();

	Super::Deinitialize();
}

// ============================================
// Slot Access
// ============================================

UInv_HotbarSlotVM* UInv_HotbarVM::GetSlotAt(uint8 Index) const
{
	if (Index < Slots.Num())
	{
		return Slots[Index];
	}
	return nullptr;
}

int32 UInv_HotbarVM::GetSlotCount() const
{
	return Slots.Num();
}

// ============================================
// Selection State
// ============================================

UInv_HotbarSlotVM* UInv_HotbarVM::GetSelectedSlot() const
{
	return GetSlotAt(SelectedSlotIndex);
}

void UInv_HotbarVM::SelectSlot(uint8 Index)
{
	if (HotbarComponent.IsValid())
	{
		HotbarComponent->SelectSlot(Index);
	}
}

// ============================================
// Cycling
// ============================================

void UInv_HotbarVM::CycleNext()
{
	if (HotbarComponent.IsValid())
	{
		HotbarComponent->CycleNext();
	}
}

void UInv_HotbarVM::CyclePrevious()
{
	if (HotbarComponent.IsValid())
	{
		HotbarComponent->CyclePrevious();
	}
}

UInv_HotbarSlotVM* UInv_HotbarVM::GetPreviousSlot() const
{
	if (Slots.Num() == 0)
	{
		return nullptr;
	}

	const int32 PrevIndex = SelectedSlotIndex == 0 ? Slots.Num() - 1 : SelectedSlotIndex - 1;
	return GetSlotAt(PrevIndex);
}

UInv_HotbarSlotVM* UInv_HotbarVM::GetCurrentSlot() const
{
	return GetSelectedSlot();
}

UInv_HotbarSlotVM* UInv_HotbarVM::GetNextSlot() const
{
	if (Slots.Num() == 0)
	{
		return nullptr;
	}

	const int32 NextIndex = (SelectedSlotIndex + 1) % Slots.Num();
	return GetSlotAt(NextIndex);
}

// ============================================
// Actions
// ============================================

void UInv_HotbarVM::UseSlot(uint8 SlotIndex)
{
	if (HotbarComponent.IsValid())
	{
		HotbarComponent->UseItemInSlot(SlotIndex);
	}
}

void UInv_HotbarVM::ClearSlot(uint8 SlotIndex)
{
	if (HotbarComponent.IsValid())
	{
		HotbarComponent->Server_ClearSlot(SlotIndex);
	}
}

void UInv_HotbarVM::AssignItemToSlot(UInv_InventoryItem* Item, uint8 SlotIndex)
{
	if (HotbarComponent.IsValid())
	{
		HotbarComponent->Server_AssignItemToSlot(Item, SlotIndex);
	}
}

void UInv_HotbarVM::SwapSlots(uint8 SlotA, uint8 SlotB)
{
	if (HotbarComponent.IsValid())
	{
		HotbarComponent->Server_SwapSlots(SlotA, SlotB);
	}
}

UInv_InventoryItem* UInv_HotbarVM::GetInventoryItemAt(uint8 SlotIndex) const
{
	if (HotbarComponent.IsValid())
	{
		return HotbarComponent->GetItemInSlot(SlotIndex);
	}
	return nullptr;
}

bool UInv_HotbarVM::IsInventoryMode() const
{
	if (HotbarComponent.IsValid())
	{
		return HotbarComponent->GetHotbarMode() == EInv_HotbarMode::Inventory;
	}
	return false;
}

// ============================================
// Internal - Called by Component
// ============================================

void UInv_HotbarVM::OnSelectedSlotChangedInternal(uint8 NewSlotIndex)
{
	SelectedSlotIndex = NewSlotIndex;
	UpdateSlotSelectionStates();

	// Broadcast changes for UPROPERTY fields with FieldNotify
	BroadcastFieldValueChanged(ThisClass::FFieldNotificationClassDescriptor::SelectedSlotIndex);
	// Note: Function getters (GetSelectedSlot, GetPreviousSlot, etc.) are not FieldNotify properties

	OnSelectionChanged.Broadcast(SelectedSlotIndex);
}

void UInv_HotbarVM::OnSlotChangedInternal(uint8 SlotIndex, UInv_InventoryItem* Item)
{
	RefreshSlotData(SlotIndex);
}

// ============================================
// Private - Slot Management
// ============================================

void UInv_HotbarVM::CreateSlotViewModels()
{
	DestroySlotViewModels();

	if (!HotbarComponent.IsValid())
	{
		return;
	}

	const uint8 SlotCount = HotbarComponent->GetSlotCount();
	Slots.Reserve(SlotCount);

	for (uint8 i = 0; i < SlotCount; ++i)
	{
		UInv_HotbarSlotVM* SlotVM = NewObject<UInv_HotbarSlotVM>(this);
		SlotVM->InitializeSlot(i, this);

		// Get initial item data
		RefreshSlotData(i);

		Slots.Add(SlotVM);
	}

	BroadcastFieldValueChanged(ThisClass::FFieldNotificationClassDescriptor::Slots);
	BroadcastFieldValueChanged(ThisClass::FFieldNotificationClassDescriptor::GetSlotCount);
}

void UInv_HotbarVM::DestroySlotViewModels()
{
	for (UInv_HotbarSlotVM* SlotVM : Slots)
	{
		if (SlotVM)
		{
			SlotVM->Deinitialize();
		}
	}
	Slots.Empty();
}

void UInv_HotbarVM::BindToComponent()
{
	if (HotbarComponent.IsValid())
	{
		HotbarComponent->OnSlotChanged.AddDynamic(this, &UInv_HotbarVM::HandleSlotChanged);
		HotbarComponent->OnSelectedSlotChanged.AddDynamic(this, &UInv_HotbarVM::HandleSelectedSlotChanged);
		HotbarComponent->OnHotbarCycled.AddDynamic(this, &UInv_HotbarVM::HandleCycled);
	}
}

void UInv_HotbarVM::UnbindFromComponent()
{
	if (HotbarComponent.IsValid())
	{
		HotbarComponent->OnSlotChanged.RemoveDynamic(this, &UInv_HotbarVM::HandleSlotChanged);
		HotbarComponent->OnSelectedSlotChanged.RemoveDynamic(this, &UInv_HotbarVM::HandleSelectedSlotChanged);
		HotbarComponent->OnHotbarCycled.RemoveDynamic(this, &UInv_HotbarVM::HandleCycled);
	}
}

void UInv_HotbarVM::UpdateSlotSelectionStates()
{
	for (int32 i = 0; i < Slots.Num(); ++i)
	{
		if (Slots[i])
		{
			Slots[i]->SetSelected(i == SelectedSlotIndex);
		}
	}
}

void UInv_HotbarVM::RefreshSlotData(uint8 SlotIndex)
{
	if (SlotIndex >= Slots.Num() || !HotbarComponent.IsValid())
	{
		return;
	}

	UInv_HotbarSlotVM* SlotVM = Slots[SlotIndex];
	if (!SlotVM)
	{
		return;
	}

	UInv_InventoryItem* Item = HotbarComponent->GetItemInSlot(SlotIndex);
	if (Item)
	{
		// Get or create ItemVM from the item (use this HotbarVM as outer)
		UInv_ItemVM* ItemVM = Item->GetOrCreateViewModel(this);
		SlotVM->UpdateFromItem(ItemVM);
	}
	else
	{
		SlotVM->ClearSlot();
	}
}

// ============================================
// Delegate Handlers
// ============================================

void UInv_HotbarVM::HandleSlotChanged(uint8 SlotIndex, UInv_InventoryItem* Item)
{
	OnSlotChangedInternal(SlotIndex, Item);
}

void UInv_HotbarVM::HandleSelectedSlotChanged(uint8 NewSlotIndex)
{
	OnSelectedSlotChangedInternal(NewSlotIndex);
}

void UInv_HotbarVM::HandleCycled(int32 Direction)
{
	OnCycled.Broadcast(Direction);
}
