#include "HotbarManagement/Components/Inv_HotbarComponent.h"
#include "InventoryManagement/Components/Inv_InventoryComponent.h"
#include "EquipmentManagement/Inv_EquipmentComponent.h"
#include "EquipmentManagement/EquipActor/Inv_WeaponActorBase.h"
#include "Items/Inv_InventoryItem.h"
#include "Items/Manifest/Inv_ItemManifest.h"
#include "Items/Fragments/Inv_ItemFragment.h"
#include "ViewModels/Inv_HotbarVM.h"
#include "Net/UnrealNetwork.h"

DEFINE_LOG_CATEGORY_STATIC(LogInvHotbarComp, Log, All);

UInv_HotbarComponent::UInv_HotbarComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UInv_HotbarComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ThisClass, Slots);
	DOREPLIFETIME(ThisClass, SelectedSlotIndex);
}

void UInv_HotbarComponent::BeginPlay()
{
	Super::BeginPlay();

	UE_LOG(LogInvHotbarComp, Log, TEXT("HotbarComponent::BeginPlay - Mode: %s"),
		HotbarMode == EInv_HotbarMode::Inventory ? TEXT("Inventory") : TEXT("Equipment"));

	// Initialize on server
	if (GetOwner()->HasAuthority())
	{
		InitializeHotbar();
	}

	// Create ViewModel for local controllers
	if (const APlayerController* PC = Cast<APlayerController>(GetOwner()))
	{
		if (PC->IsLocalController())
		{
			EnsureViewModelCreated();
		}
	}

	// Bind to inventory if in Inventory mode
	if (HotbarMode == EInv_HotbarMode::Inventory)
	{
		BindToInventoryComponent();
	}
}

void UInv_HotbarComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UnbindFromInventoryComponent();
	DestroyViewModel();

	Super::EndPlay(EndPlayReason);
}

// ============================================
// Initialization
// ============================================

void UInv_HotbarComponent::InitializeHotbar()
{
	Slots.Empty();

	if (HotbarMode == EInv_HotbarMode::Inventory)
	{
		// Create empty slots for Inventory mode
		Slots.SetNum(SlotCount);
		UE_LOG(LogInvHotbarComp, Log, TEXT("Initialized %d inventory hotbar slots"), SlotCount);
	}
	else // Equipment mode
	{
		RebuildEquipmentSlots();
	}

	// Ensure selected slot is valid
	if (SelectedSlotIndex >= Slots.Num() && Slots.Num() > 0)
	{
		SelectedSlotIndex = 0;
	}
}

void UInv_HotbarComponent::SetInventoryComponent(UInv_InventoryComponent* InInventoryComp)
{
	UnbindFromInventoryComponent();
	InventoryComponent = InInventoryComp;
	BindToInventoryComponent();
}

void UInv_HotbarComponent::SetEquipmentComponent(UInv_EquipmentComponent* InEquipmentComp)
{
	EquipmentComponent = InEquipmentComp;

	if (HotbarMode == EInv_HotbarMode::Equipment)
	{
		RebuildEquipmentSlots();
	}
}

// ============================================
// Slot Queries
// ============================================

FInv_HotbarSlotEntry UInv_HotbarComponent::GetSlotEntry(uint8 SlotIndex) const
{
	if (IsValidSlotIndex(SlotIndex))
	{
		return Slots[SlotIndex];
	}
	return FInv_HotbarSlotEntry();
}

UInv_InventoryItem* UInv_HotbarComponent::GetItemInSlot(uint8 SlotIndex) const
{
	if (!IsValidSlotIndex(SlotIndex))
	{
		return nullptr;
	}

	const FInv_HotbarSlotEntry& Entry = Slots[SlotIndex];

	if (HotbarMode == EInv_HotbarMode::Inventory)
	{
		return Entry.GetAssignedItem();
	}
	else // Equipment mode
	{
		if (EquipmentComponent.IsValid() && Entry.HasEquipSlotReference())
		{
			return EquipmentComponent->GetEquippedItem(Entry.EquipSlotKey);
		}
	}

	return nullptr;
}

bool UInv_HotbarComponent::IsSlotOccupied(uint8 SlotIndex) const
{
	return GetItemInSlot(SlotIndex) != nullptr;
}

int32 UInv_HotbarComponent::FindSlotForItem(UInv_InventoryItem* Item) const
{
	if (!Item)
	{
		return INDEX_NONE;
	}

	for (int32 i = 0; i < Slots.Num(); ++i)
	{
		if (GetItemInSlot(i) == Item)
		{
			return i;
		}
	}

	return INDEX_NONE;
}

// ============================================
// Selection State
// ============================================

void UInv_HotbarComponent::SelectSlot(uint8 SlotIndex)
{
	if (!IsValidSlotIndex(SlotIndex) || SlotIndex == SelectedSlotIndex)
	{
		return;
	}

	const uint8 OldIndex = SelectedSlotIndex;
	SelectedSlotIndex = SlotIndex;

	UE_LOG(LogInvHotbarComp, Verbose, TEXT("Selected slot changed: %d -> %d"), OldIndex, SelectedSlotIndex);

	// For Equipment mode, activate the selected weapon
	if (HotbarMode == EInv_HotbarMode::Equipment)
	{
		ApplyActiveSlotToEquipment();
	}

	OnSelectedSlotChanged.Broadcast(SelectedSlotIndex);

	// Update ViewModel
	if (HotbarViewModel)
	{
		HotbarViewModel->OnSelectedSlotChangedInternal(SelectedSlotIndex);
	}
}

UInv_InventoryItem* UInv_HotbarComponent::GetSelectedItem() const
{
	return GetItemInSlot(SelectedSlotIndex);
}

// ============================================
// Cycling
// ============================================

void UInv_HotbarComponent::CycleNext()
{
	if (Slots.Num() == 0)
	{
		return;
	}

	const uint8 NewIndex = (SelectedSlotIndex + 1) % Slots.Num();
	SelectSlot(NewIndex);
	OnHotbarCycled.Broadcast(1);
}

void UInv_HotbarComponent::CyclePrevious()
{
	if (Slots.Num() == 0)
	{
		return;
	}

	const uint8 NewIndex = SelectedSlotIndex == 0 ? Slots.Num() - 1 : SelectedSlotIndex - 1;
	SelectSlot(NewIndex);
	OnHotbarCycled.Broadcast(-1);
}

// ============================================
// Slot Assignment (Server RPCs)
// ============================================

void UInv_HotbarComponent::Server_AssignItemToSlot_Implementation(UInv_InventoryItem* Item, uint8 SlotIndex)
{
	if (HotbarMode != EInv_HotbarMode::Inventory)
	{
		UE_LOG(LogInvHotbarComp, Warning, TEXT("Cannot assign items in Equipment mode"));
		return;
	}

	if (!IsValidSlotIndex(SlotIndex))
	{
		UE_LOG(LogInvHotbarComp, Warning, TEXT("Invalid slot index: %d"), SlotIndex);
		return;
	}

	// Clear any existing slot with this item
	const int32 ExistingSlot = FindSlotForItem(Item);
	if (ExistingSlot != INDEX_NONE && ExistingSlot != SlotIndex)
	{
		Slots[ExistingSlot].Clear();
		OnSlotChanged.Broadcast(ExistingSlot, nullptr);
	}

	// Assign to new slot
	Slots[SlotIndex] = FInv_HotbarSlotEntry::FromItem(Item);
	OnSlotChanged.Broadcast(SlotIndex, Item);

	UE_LOG(LogInvHotbarComp, Log, TEXT("Assigned item to hotbar slot %d"), SlotIndex);
}

void UInv_HotbarComponent::Server_ClearSlot_Implementation(uint8 SlotIndex)
{
	if (HotbarMode != EInv_HotbarMode::Inventory)
	{
		UE_LOG(LogInvHotbarComp, Warning, TEXT("Cannot clear slots in Equipment mode"));
		return;
	}

	if (!IsValidSlotIndex(SlotIndex))
	{
		return;
	}

	Slots[SlotIndex].Clear();
	OnSlotChanged.Broadcast(SlotIndex, nullptr);
}

void UInv_HotbarComponent::Server_SwapSlots_Implementation(uint8 SlotA, uint8 SlotB)
{
	if (HotbarMode != EInv_HotbarMode::Inventory)
	{
		UE_LOG(LogInvHotbarComp, Warning, TEXT("Cannot swap slots in Equipment mode"));
		return;
	}

	if (!IsValidSlotIndex(SlotA) || !IsValidSlotIndex(SlotB))
	{
		return;
	}

	if (SlotA == SlotB)
	{
		return;
	}

	Swap(Slots[SlotA], Slots[SlotB]);

	OnSlotChanged.Broadcast(SlotA, GetItemInSlot(SlotA));
	OnSlotChanged.Broadcast(SlotB, GetItemInSlot(SlotB));
}

// ============================================
// Use Item
// ============================================

void UInv_HotbarComponent::UseSelectedItem()
{
	UseItemInSlot(SelectedSlotIndex);
}

void UInv_HotbarComponent::UseItemInSlot(uint8 SlotIndex)
{
	UInv_InventoryItem* Item = GetItemInSlot(SlotIndex);
	if (!Item)
	{
		return;
	}

	// Delegate to InventoryComponent for consuming/using
	if (InventoryComponent.IsValid())
	{
		// Check if consumable
		const FInv_ItemManifest& Manifest = Item->GetItemManifest();
		if (Manifest.GetFragmentOfType<FInv_ConsumableFragment>())
		{
			InventoryComponent->Server_ConsumeItem(Item);
		}
	}

	// For Equipment mode, the "use" action is just selecting the slot (already done)
}

// ============================================
// ViewModel
// ============================================

UInv_HotbarVM* UInv_HotbarComponent::GetHotbarViewModel()
{
	EnsureViewModelCreated();
	return HotbarViewModel;
}

void UInv_HotbarComponent::EnsureViewModelCreated()
{
	if (HotbarViewModel)
	{
		return;
	}

	HotbarViewModel = NewObject<UInv_HotbarVM>(this);
	HotbarViewModel->InitializeWithComponent(this);

	UE_LOG(LogInvHotbarComp, Log, TEXT("Created HotbarViewModel"));
}

void UInv_HotbarComponent::DestroyViewModel()
{
	if (HotbarViewModel)
	{
		HotbarViewModel->Deinitialize();
		HotbarViewModel = nullptr;
	}
}

// ============================================
// Equipment Mode Helpers
// ============================================

void UInv_HotbarComponent::ApplyActiveSlotToEquipment()
{
	if (!EquipmentComponent.IsValid())
	{
		return;
	}

	// Iterate all slots, activate selected, deactivate others
	for (int32 i = 0; i < Slots.Num(); ++i)
	{
		const FInv_HotbarSlotEntry& Entry = Slots[i];
		if (!Entry.HasEquipSlotReference())
		{
			continue;
		}

		// Get the slot entry to access the weapon actor
		const FInv_EquippedSlotEntry* SlotEntry = EquipmentComponent->GetSlotEntry(Entry.EquipSlotKey);
		if (!SlotEntry || !SlotEntry->HasActor())
		{
			continue;
		}

		AInv_WeaponActorBase* WeaponActor = SlotEntry->GetActor();
		if (!WeaponActor)
		{
			continue;
		}

		if (i == SelectedSlotIndex)
		{
			WeaponActor->Activate();
		}
		else
		{
			WeaponActor->Deactivate();
		}
	}
}

void UInv_HotbarComponent::RebuildEquipmentSlots()
{
	Slots.Empty();

	if (!EquipmentComponent.IsValid() || !EquipmentTypeFilter.IsValid())
	{
		UE_LOG(LogInvHotbarComp, Warning, TEXT("Cannot rebuild equipment slots - missing component or filter"));
		return;
	}

	// Get all occupied slots and filter by type
	TArray<FInv_EquipSlotKey> AllOccupiedSlots = EquipmentComponent->GetOccupiedSlots();

	for (const FInv_EquipSlotKey& SlotKey : AllOccupiedSlots)
	{
		// Check if this slot matches our filter
		if (SlotKey.EquipmentType.MatchesTag(EquipmentTypeFilter))
		{
			Slots.Add(FInv_HotbarSlotEntry::FromEquipSlot(SlotKey));
		}
	}

	UE_LOG(LogInvHotbarComp, Log, TEXT("Rebuilt equipment slots: %d slots for type %s"),
		Slots.Num(), *EquipmentTypeFilter.ToString());

	// Ensure selected slot is valid
	if (SelectedSlotIndex >= Slots.Num() && Slots.Num() > 0)
	{
		SelectedSlotIndex = 0;
	}

	// Apply active slot
	ApplyActiveSlotToEquipment();
}

// ============================================
// Inventory Mode Helpers
// ============================================

void UInv_HotbarComponent::OnInventoryItemRemoved(UInv_InventoryItem* Item)
{
	if (HotbarMode != EInv_HotbarMode::Inventory)
	{
		return;
	}

	const int32 SlotIndex = FindSlotForItem(Item);
	if (SlotIndex != INDEX_NONE)
	{
		Slots[SlotIndex].Clear();
		OnSlotChanged.Broadcast(SlotIndex, nullptr);
	}
}

void UInv_HotbarComponent::BindToInventoryComponent()
{
	if (InventoryComponent.IsValid())
	{
		InventoryComponent->OnItemRemoved.AddDynamic(this, &UInv_HotbarComponent::OnInventoryItemRemoved);
	}
}

void UInv_HotbarComponent::UnbindFromInventoryComponent()
{
	if (InventoryComponent.IsValid())
	{
		InventoryComponent->OnItemRemoved.RemoveDynamic(this, &UInv_HotbarComponent::OnInventoryItemRemoved);
	}
}
