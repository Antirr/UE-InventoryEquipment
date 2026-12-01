#include "Widgets/Inventory/Slots/Inv_EquipSlot.h"
#include "ViewModels/Inv_EquipSlotVM.h"
#include "ViewModels/Inv_ItemVM.h"
#include "ViewModels/Inv_SelectionVM.h"
#include "EquipmentManagement/Inv_EquipmentComponent.h"
#include "InventoryManagement/Utils/Inv_InventoryStatics.h"
#include "Widgets/Inventory/SlottedItems/Inv_SlottedItem.h"
#include "Components/Image.h"

// ============================================
// Lifecycle
// ============================================

void UInv_EquipSlot::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	UpdateSlotTypeIcon();
}

// ============================================
// Slot Identity
// ============================================

void UInv_EquipSlot::SetSlotIdentity(const FGameplayTag& InTag, uint8 InIndex)
{
	SlotTypeTag = InTag;
	SlotIndex = InIndex;
	UpdateSlotTypeIcon();
}

// ============================================
// CanPlace Override
// ============================================

bool UInv_EquipSlot::CanPlace_Implementation(UInv_ItemVM* ItemVM) const
{
	if (!ItemVM)
	{
		return false;
	}

	// If no slot type tag, accept anything (like base GridSlot)
	if (!SlotTypeTag.IsValid())
	{
		return true;
	}

	// Get item's type tag
	FGameplayTag ItemTypeTag = ItemVM->ItemType;
	if (!ItemTypeTag.IsValid())
	{
		return false;
	}

	if (bDirectMatch)
	{
		// Direct match: item tag must match slot tag exactly
		return ItemTypeTag.MatchesTagExact(SlotTypeTag);
	}
	else
	{
		// Parent match: item tag must be child of or match slot tag
		// e.g., "Equipment.Weapon.Sword" matches slot "Equipment.Weapon"
		return ItemTypeTag.MatchesTag(SlotTypeTag);
	}
}

// ============================================
// EquipSlotVM Creation (returned to Blueprint for storage)
// ============================================

UInv_EquipSlotVM* UInv_EquipSlot::CreateViewModelForLocalPlayer()
{
	APlayerController* PC = GetOwningPlayer();
	if (!IsValid(PC))
	{
		UE_LOG(LogTemp, Warning, TEXT("EquipSlot::CreateViewModelForLocalPlayer: No owning player controller for slot %s[%d]"),
			*SlotTypeTag.ToString(), SlotIndex);
		return nullptr;
	}

	// Get the equipment component from the player controller
	UInv_EquipmentComponent* EquipComp = PC->FindComponentByClass<UInv_EquipmentComponent>();
	if (!EquipComp)
	{
		// Try to find it on the pawn
		if (APawn* Pawn = PC->GetPawn())
		{
			EquipComp = Pawn->FindComponentByClass<UInv_EquipmentComponent>();
		}
	}

	if (!EquipComp)
	{
		UE_LOG(LogTemp, Warning, TEXT("EquipSlot::CreateViewModelForLocalPlayer: Could not find EquipmentComponent for slot %s[%d]"),
			*SlotTypeTag.ToString(), SlotIndex);
		return nullptr;
	}

	return CreateViewModel(EquipComp);
}

UInv_EquipSlotVM* UInv_EquipSlot::CreateViewModel(UInv_EquipmentComponent* InEquipmentComponent)
{
	if (!IsValid(InEquipmentComponent))
	{
		UE_LOG(LogTemp, Warning, TEXT("EquipSlot::CreateViewModel: Invalid EquipmentComponent for slot %s[%d]"),
			*SlotTypeTag.ToString(), SlotIndex);
		return nullptr;
	}

	// Create the ViewModel (returned to Blueprint for storage and binding)
	UInv_EquipSlotVM* NewVM = NewObject<UInv_EquipSlotVM>(this);
	if (!NewVM)
	{
		UE_LOG(LogTemp, Error, TEXT("EquipSlot::CreateViewModel: Failed to create EquipSlotVM for slot %s[%d]"),
			*SlotTypeTag.ToString(), SlotIndex);
		return nullptr;
	}

	// Setup the ViewModel with this slot's configuration and component
	NewVM->SetupSlot(SlotTypeTag, SlotIndex, InEquipmentComponent);

	// Pass behavior settings from widget to ViewModel
	NewVM->ClickBehavior = ClickBehavior;
	NewVM->bDirectMatch = bDirectMatch;

	// Notify Blueprint (so it can store and bind to the VM)
	OnEquipSlotViewModelSet(NewVM);

	UE_LOG(LogTemp, Log, TEXT("EquipSlot::CreateViewModel: Created EquipSlotVM for slot %s[%d]"),
		*SlotTypeTag.ToString(), SlotIndex);

	return NewVM;
}

// ============================================
// Click Processing (with visual sync)
// ============================================

void UInv_EquipSlot::ProcessSlotClick(UInv_EquipSlotVM* InViewModel)
{
	if (!InViewModel)
	{
		UE_LOG(LogTemp, Warning, TEXT("EquipSlot::ProcessSlotClick: No ViewModel provided for slot %s[%d]"),
			*SlotTypeTag.ToString(), SlotIndex);
		return;
	}

	// Check state before click
	const bool bWasOccupied = InViewModel->IsOccupied();
	UInv_ItemVM* PreviousItem = InViewModel->EquippedItem;

	UE_LOG(LogTemp, Log, TEXT("EquipSlot::ProcessSlotClick: Before click - WasOccupied: %s, PreviousItem: %s"),
		bWasOccupied ? TEXT("true") : TEXT("false"),
		PreviousItem ? *PreviousItem->GetDisplayName().ToString() : TEXT("nullptr"));

	// Process the click through the VM
	InViewModel->HandleSlotClicked(this);

	// Check state after click
	const bool bIsOccupiedNow = InViewModel->IsOccupied();
	UInv_ItemVM* CurrentItem = InViewModel->EquippedItem;

	UE_LOG(LogTemp, Log, TEXT("EquipSlot::ProcessSlotClick: After click - IsOccupied: %s, CurrentItem: %s"),
		bIsOccupiedNow ? TEXT("true") : TEXT("false"),
		CurrentItem ? *CurrentItem->GetDisplayName().ToString() : TEXT("nullptr"));

	// Sync visual state
	SyncVisualWithViewModel(InViewModel);
}

void UInv_EquipSlot::SyncVisualWithViewModel(UInv_EquipSlotVM* InViewModel)
{
	if (!InViewModel)
	{
		return;
	}

	const bool bVMIsOccupied = InViewModel->IsOccupied();
	const bool bWidgetIsOccupied = IsOccupied();

	UE_LOG(LogTemp, Log, TEXT("EquipSlot::SyncVisualWithViewModel: VM occupied: %s, Widget occupied: %s"),
		bVMIsOccupied ? TEXT("true") : TEXT("false"),
		bWidgetIsOccupied ? TEXT("true") : TEXT("false"));

	if (bVMIsOccupied && !bWidgetIsOccupied)
	{
		// VM has item but widget doesn't - broadcast for Blueprint to create SlottedItem
		UE_LOG(LogTemp, Log, TEXT("EquipSlot::SyncVisualWithViewModel: Broadcasting OnEquipSlotVisualUpdated"));
		OnEquipSlotVisualUpdated.Broadcast(this, InViewModel->EquippedItem);
	}
	else if (!bVMIsOccupied && bWidgetIsOccupied)
	{
		// VM is empty but widget has item - clear the visual
		UE_LOG(LogTemp, Log, TEXT("EquipSlot::SyncVisualWithViewModel: Clearing SlottedItem visual"));
		ClearSlottedItem();
		OnEquipSlotVisualCleared.Broadcast(this);
	}

	// Update slot type icon visibility
	UpdateSlotTypeIcon();
}

// ============================================
// UInv_FocusableWidget Overrides
// ============================================

void UInv_EquipSlot::HandleClicked()
{
	UE_LOG(LogTemp, Log, TEXT("EquipSlot::HandleClicked: Slot %s[%d] clicked"),
		*SlotTypeTag.ToString(), SlotIndex);

	// Broadcast for external listeners (Blueprint handles routing to VM)
	OnEquipSlotClicked.Broadcast(this, SlotTypeTag);
}

void UInv_EquipSlot::HandleHovered()
{
	// Check if we have a picked up item that could be equipped here
	if (UInv_SelectionVM* Selection = GetSelectionVM())
	{
		if (Selection->HasPickedUpItem())
		{
			UInv_ItemVM* PickedUp = Selection->PickedUpItem;

			if (CanPlace(PickedUp))
			{
				// Valid equipment for this slot - show as drop target
				SetSelectionVisible(true);

				// Hide slot type icon when showing valid drop
				if (Image_SlotTypeIcon)
				{
					Image_SlotTypeIcon->SetVisibility(ESlateVisibility::Collapsed);
				}
			}
		}
	}
}

void UInv_EquipSlot::HandleUnhovered()
{
	SetSelectionVisible(false);

	// Restore slot type icon if no item equipped
	UpdateSlotTypeIcon();
}

void UInv_EquipSlot::HandleContextAction()
{
	// Right-click: unequip item if occupied - handled by Blueprint
}

// ============================================
// Internal
// ============================================

void UInv_EquipSlot::UpdateSlotTypeIcon()
{
	if (Image_SlotTypeIcon)
	{
		// Show icon only when slot is empty
		bool bShowIcon = !IsOccupied();
		Image_SlotTypeIcon->SetVisibility(bShowIcon ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
}

// ============================================
// SlottedItem Override
// ============================================

void UInv_EquipSlot::SetSlottedItem(UInv_SlottedItem* InSlottedItem)
{
	// Unbind from previous SlottedItem if any
	if (UInv_SlottedItem* OldSlottedItem = GetSlottedItem())
	{
		OldSlottedItem->OnSlottedItemClicked.RemoveDynamic(this, &ThisClass::OnSlottedItemClickedHandler);
	}

	// Call parent to actually set the SlottedItem
	Super::SetSlottedItem(InSlottedItem);

	// Bind to new SlottedItem's click event
	if (InSlottedItem)
	{
		InSlottedItem->OnSlottedItemClicked.AddDynamic(this, &ThisClass::OnSlottedItemClickedHandler);

		UE_LOG(LogTemp, Log, TEXT("EquipSlot::SetSlottedItem: Bound to SlottedItem click for slot %s[%d]"),
			*SlotTypeTag.ToString(), SlotIndex);
	}
}

void UInv_EquipSlot::OnSlottedItemClickedHandler(UInv_SlottedItem* SlottedItem)
{
	UE_LOG(LogTemp, Log, TEXT("EquipSlot::OnSlottedItemClickedHandler: SlottedItem clicked in slot %s[%d], routing to HandleClicked"),
		*SlotTypeTag.ToString(), SlotIndex);

	// Route the click through HandleClicked which broadcasts OnEquipSlotClicked
	// Blueprint handles routing to the ViewModel's ProcessSlotClick
	HandleClicked();
}
