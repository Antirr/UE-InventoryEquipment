// Fill out your copyright notice in the Description page of Project Settings.


#include "Widgets/Inventory/GridSlots/Inv_EquippedGridSlot.h"

#include "Blueprint/WidgetLayoutLibrary.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "EquipmentManagement/Inv_EquipmentComponent.h"
#include "InventoryManagement/Components/Inv_InventoryComponent.h"
#include "InventoryManagement/Utils/Inv_InventoryStatics.h"
#include "Items/Inv_InventoryItem.h"
#include "Items/Fragments/Inv_ItemFragment.h"
#include "ViewModels/Inv_GridSlotVM.h"
#include "ViewModels/Inv_InventoryVM.h"
#include "ViewModels/Inv_ItemVM.h"
#include "ViewModels/Inv_SelectionVM.h"
#include "ViewModels/Inv_EquipSlotVM.h"
#include "Widgets/Inventory/SlottedItems/Inv_SlottedItem.h"

// ============================================
// Item Access
// ============================================

UInv_InventoryItem* UInv_EquippedGridSlot::GetEquippedInventoryItem() const
{
	if (IsValid(EquippedSlottedItem))
	{
		return EquippedSlottedItem->GetInventoryItem();
	}
	return nullptr;
}

// ============================================
// UInv_FocusableWidget Overrides
// ============================================

void UInv_EquippedGridSlot::HandleClicked()
{
	UE_LOG(LogTemp, Log, TEXT("EquippedGridSlot::HandleClicked: Slot %s[%d] clicked"),
		*EquipmentTypeTag.ToString(), SlotIndex);

	// Call the method that Blueprint binds to EquipSlotVM via MVVM
	NotifySlotClicked();

	// Broadcast for external listeners (e.g., SpatialInventory)
	OnEquippedSlotClicked.Broadcast(this, EquipmentTypeTag);
}

void UInv_EquippedGridSlot::HandleHovered()
{
	// EquipSlots do NOT update SelectionVM on hover (no ItemDescription shown)
	// Just update visual feedback for drop target indication

	// Check if we have a picked up item that could be equipped here
	if (UInv_SelectionVM* Selection = UInv_InventoryStatics::GetLocalSelectionVM(this))
	{
		if (Selection->HasPickedUpItem())
		{
			UInv_ItemVM* PickedUp = Selection->PickedUpItem;
			if (PickedUp && PickedUp->bIsEquipment && PickedUp->ItemType.MatchesTag(EquipmentTypeTag))
			{
				// Valid equipment for this slot - highlight as drop target
				if (UInv_GridSlotVM* SlotVM = GetViewModel())
				{
					SlotVM->SetSlotState(EInv_GridSlotState::Selected);
				}
				if (Image_EquipmentType)
				{
					Image_EquipmentType->SetVisibility(ESlateVisibility::Collapsed);
				}
			}
		}
	}
}

void UInv_EquippedGridSlot::HandleUnhovered()
{
	// Restore equipment icon if no item is equipped
	if (!IsValid(EquippedSlottedItem) && Image_EquipmentType)
	{
		Image_EquipmentType->SetVisibility(ESlateVisibility::Visible);
	}

	// Restore slot state to Unoccupied or Occupied
	if (UInv_GridSlotVM* SlotVM = GetViewModel())
	{
		SlotVM->SetSlotState(IsValid(EquippedSlottedItem) ? EInv_GridSlotState::Occupied : EInv_GridSlotState::Unoccupied);
	}
}

void UInv_EquippedGridSlot::HandleContextAction()
{
	// In Auto mode, right-click triggers auto-unequip
	if (ClickBehavior == EInv_EquipSlotClickBehavior::OpenFilteredInventory)
	{
		if (!HasEquippedItem())
		{
			return;
		}

		// Get the local EquipmentComponent and unequip
		if (APlayerController* PC = GetOwningPlayer())
		{
			UInv_EquipmentComponent* EquipComp = PC->FindComponentByClass<UInv_EquipmentComponent>();
			if (!EquipComp)
			{
				if (APawn* Pawn = PC->GetPawn())
				{
					EquipComp = Pawn->FindComponentByClass<UInv_EquipmentComponent>();
				}
			}

			if (EquipComp)
			{
				EquipComp->UnequipWeaponFromSlot(GetSlotKey());
			}
		}
	}

	// In Manual mode, right-click does nothing
}

UInv_SlottedItem* UInv_EquippedGridSlot::OnItemEquipped(UInv_InventoryItem* Item, const FGameplayTag& EquipmentTag, float TileSize)
{
	if (!EquipmentTag.MatchesTagExact(EquipmentTypeTag)) return nullptr;

	// Get grid fragment for sizing, default to 1x1 if not present
	const FInv_GridFragment* GridFragment = Item->GetItemManifest().GetFragmentOfType<FInv_GridFragment>();

	FIntPoint GridDimensions = FIntPoint(1, 1);
	float GridPadding = 0.f;

	if (GridFragment)
	{
		GridDimensions = GridFragment->GetGridSize();
		GridPadding = GridFragment->GetGridPadding();
	}

	const float IconTileWidth = TileSize - GridPadding * 2;
	const FVector2D DrawSize = FVector2D(GridDimensions.X * IconTileWidth, GridDimensions.Y * IconTileWidth);

	EquippedSlottedItem = CreateWidget<UInv_SlottedItem>(GetOwningPlayer(), SlottedItemClass);

	// Configure for equip slot behavior: no description, no context menu
	EquippedSlottedItem->bShowDescriptionOnHover = false;
	EquippedSlottedItem->bAllowContextMenu = false;

	// Set click mode based on behavior
	if (ClickBehavior == EInv_EquipSlotClickBehavior::EquipPickedUpItem)
	{
		EquippedSlottedItem->SetClickMode(EInv_SlottedItemClickMode::PickUp);
	}
	else
	{
		EquippedSlottedItem->SetClickMode(EInv_SlottedItemClickMode::Disabled);
	}

	// Set ItemViewModel from InventoryViewModel - visual bindings handled in Blueprint
	if (UInv_InventoryComponent* InvComp = UInv_InventoryStatics::GetInventoryComponent(GetOwningPlayer()))
	{
		if (UInv_InventoryVM* InvViewModel = InvComp->GetInventoryViewModel())
		{
			if (UInv_ItemVM* ItemVM = InvViewModel->FindViewModelForItem(Item))
			{
				EquippedSlottedItem->SetItemViewModel(ItemVM);
			}
		}
	}

	// Update slot state to occupied
	if (UInv_GridSlotVM* SlotVM = GetViewModel())
	{
		SlotVM->SetSlotState(EInv_GridSlotState::Occupied);
	}

	Overlay_Root->AddChildToOverlay(EquippedSlottedItem);
	FGeometry OverlayGeometry = Overlay_Root->GetCachedGeometry();
	auto OverlaySize = OverlayGeometry.Size;

	const float LeftPadding = OverlaySize.X * 0.5f - DrawSize.X * 0.5f;
	const float TopPadding = OverlaySize.Y * 0.5f - DrawSize.Y * 0.5f;

	UOverlaySlot* OverlaySlot = UWidgetLayoutLibrary::SlotAsOverlaySlot(EquippedSlottedItem);
	OverlaySlot->SetPadding(FMargin(LeftPadding, TopPadding));

	return EquippedSlottedItem;
}

// ============================================
// ViewModel Creation
// ============================================

UInv_EquipSlotVM* UInv_EquippedGridSlot::CreateViewModelForLocalPlayer()
{
	APlayerController* PC = GetOwningPlayer();
	if (!IsValid(PC))
	{
		UE_LOG(LogTemp, Warning, TEXT("EquippedGridSlot::CreateViewModelForLocalPlayer: No owning player controller for slot %s[%d]"),
			*EquipmentTypeTag.ToString(), SlotIndex);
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
		UE_LOG(LogTemp, Warning, TEXT("EquippedGridSlot::CreateViewModelForLocalPlayer: Could not find EquipmentComponent for slot %s[%d]"),
			*EquipmentTypeTag.ToString(), SlotIndex);
		return nullptr;
	}

	return CreateViewModel(EquipComp);
}

UInv_EquipSlotVM* UInv_EquippedGridSlot::CreateViewModel(UInv_EquipmentComponent* InEquipmentComponent)
{
	if (!IsValid(InEquipmentComponent))
	{
		UE_LOG(LogTemp, Warning, TEXT("EquippedGridSlot::CreateViewModel: Invalid EquipmentComponent for slot %s[%d]"),
			*EquipmentTypeTag.ToString(), SlotIndex);
		return nullptr;
	}

	// Create the ViewModel
	UInv_EquipSlotVM* NewViewModel = NewObject<UInv_EquipSlotVM>(this);
	if (!NewViewModel)
	{
		UE_LOG(LogTemp, Error, TEXT("EquippedGridSlot::CreateViewModel: Failed to create EquipSlotVM for slot %s[%d]"),
			*EquipmentTypeTag.ToString(), SlotIndex);
		return nullptr;
	}

	// Setup the ViewModel with this slot's configuration and component
	NewViewModel->SetupSlot(EquipmentTypeTag, SlotIndex, InEquipmentComponent);

	// Pass behavior settings from widget to ViewModel
	NewViewModel->ClickBehavior = ClickBehavior;
	NewViewModel->bDirectMatch = bDirectMatch;

	UE_LOG(LogTemp, Log, TEXT("EquippedGridSlot::CreateViewModel: Created EquipSlotVM for slot %s[%d], ClickBehavior: %s, DirectMatch: %s, EquipmentComponent: %s"),
		*EquipmentTypeTag.ToString(), SlotIndex,
		ClickBehavior == EInv_EquipSlotClickBehavior::EquipPickedUpItem ? TEXT("EquipPickedUpItem") : TEXT("OpenFilteredInventory"),
		bDirectMatch ? TEXT("true") : TEXT("false"),
		*InEquipmentComponent->GetName());

	return NewViewModel;
}
