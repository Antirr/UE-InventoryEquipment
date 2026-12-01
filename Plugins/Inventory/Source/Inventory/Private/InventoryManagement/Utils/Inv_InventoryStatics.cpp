// Fill out your copyright notice in the Description page of Project Settings.


#include "InventoryManagement/Utils/Inv_InventoryStatics.h"

#include "InventoryManagement/Components/Inv_InventoryComponent.h"
#include "Items/Components/Inv_ItemComponent.h"
#include "Items/Manifest/Inv_ItemManifest.h"
#include "Widgets/Inventory/InventoryBase/Inv_InventoryBase.h"
#include "Widgets/Inventory/HoverItem/Inv_HoverItem.h"
#include "ViewModels/Inv_SelectionVM.h"
#include "ViewModels/Inv_ItemVM.h"
#include "Settings/Inv_DeveloperSettings.h"
#include "UI/Inv_UIManagerSubsystem.h"
#include "Engine/LocalPlayer.h"
#include "Kismet/GameplayStatics.h"

// Static member definition
TWeakObjectPtr<UInv_HoverItem> UInv_InventoryStatics::GlobalHoverItem;

UInv_InventoryComponent* UInv_InventoryStatics::GetInventoryComponent(const APlayerController* PlayerController)
{
	if (!IsValid(PlayerController)) return nullptr;
	UInv_InventoryComponent* InventoryComponent = PlayerController->FindComponentByClass<UInv_InventoryComponent>();
	return InventoryComponent;
}

FGameplayTag UInv_InventoryStatics::GetItemTypeFromItemComponent(UInv_ItemComponent* ItemComp)
{
	if (!IsValid(ItemComp)) return FGameplayTag();
	return ItemComp->GetItemManifest().GetItemType();
}

UInv_InventoryBase* UInv_InventoryStatics::GetInventoryWidget(APlayerController* PC)
{
	if (!IsValid(PC)) return nullptr;

	// Get inventory menu directly from the InventoryComponent
	// (it owns the widget reference regardless of legacy or CommonUI mode)
	UInv_InventoryComponent* IC = GetInventoryComponent(PC);
	if (!IsValid(IC)) return nullptr;

	return IC->GetInventoryMenu();
}

void UInv_InventoryStatics::ItemHovered(APlayerController* PC, UInv_InventoryItem* Item)
{
	UInv_InventoryBase* InventoryBase = GetInventoryWidget(PC);
	if (!IsValid(InventoryBase)) return;

	InventoryBase->OnItemHovered(Item);
}

void UInv_InventoryStatics::ItemUnHovered(APlayerController* PC)
{
	UInv_InventoryBase* InventoryBase = GetInventoryWidget(PC);
	if (!IsValid(InventoryBase)) return;

	InventoryBase->OnItemUnhovered();
}

UInv_HoverItem* UInv_InventoryStatics::GetHoverItem(APlayerController* PC)
{
	UInv_InventoryBase* InventoryBase = GetInventoryWidget(PC);
	if (!IsValid(InventoryBase)) return nullptr;

	return InventoryBase->GetHoverItem();
}

UInv_SelectionVM* UInv_InventoryStatics::GetSelectionVM(APlayerController* PC)
{
	if (!IsValid(PC)) return nullptr;

	ULocalPlayer* LocalPlayer = PC->GetLocalPlayer();
	if (!LocalPlayer) return nullptr;

	UInv_UIManagerSubsystem* UIManager = LocalPlayer->GetSubsystem<UInv_UIManagerSubsystem>();
	if (!UIManager) return nullptr;

	return UIManager->GetSelectionVM();
}

UInv_SelectionVM* UInv_InventoryStatics::GetLocalSelectionVM(const UObject* WorldContextObject)
{
	if (!WorldContextObject) return nullptr;

	// Get the first local player controller
	APlayerController* PC = UGameplayStatics::GetPlayerController(WorldContextObject, 0);
	return GetSelectionVM(PC);
}

// ============================================
// Unified PickUp/Clear Item Management
// ============================================

void UInv_InventoryStatics::PickUpItem(UObject* WorldContext, UInv_ItemVM* ItemVM, int32 SourceSlotIndex)
{
	// Get settings for HoverItem
	const UInv_DeveloperSettings* Settings = UInv_DeveloperSettings::Get();
	if (!Settings || !Settings->HoverItemWidgetClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("InventoryStatics::PickUpItem: No HoverItemWidgetClass set in Inventory Settings. Configure in Project Settings -> Game -> Inventory Settings -> UI|HoverItem"));
		return;
	}

	// Delegate to the config version
	PickUpItemWithConfig(WorldContext, ItemVM, Settings->HoverItemWidgetClass, Settings->HoverItemSize, 1.0f, SourceSlotIndex);
}

void UInv_InventoryStatics::PickUpItemWithConfig(UObject* WorldContext, UInv_ItemVM* ItemVM,
	TSubclassOf<UInv_HoverItem> HoverItemClass, float TileSize, float SizeMultiplier, int32 SourceSlotIndex)
{
	if (!WorldContext || !ItemVM) return;

	APlayerController* PC = UGameplayStatics::GetPlayerController(WorldContext, 0);
	if (!PC) return;

	if (!HoverItemClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("InventoryStatics::PickUpItemWithConfig: No HoverItemClass provided"));
		return;
	}

	// Set SelectionVM's picked up item
	if (UInv_SelectionVM* Selection = GetLocalSelectionVM(WorldContext))
	{
		Selection->SetPickedUpItem(ItemVM);
	}

	// Clear existing HoverItem if any
	if (GlobalHoverItem.IsValid())
	{
		GlobalHoverItem->Clear();
		GlobalHoverItem->RemoveFromParent();
		GlobalHoverItem.Reset();
	}

	// Create new HoverItem widget
	GlobalHoverItem = CreateWidget<UInv_HoverItem>(PC, HoverItemClass);
	if (!GlobalHoverItem.IsValid())
	{
		UE_LOG(LogTemp, Error, TEXT("InventoryStatics::PickUpItemWithConfig: Failed to create HoverItem widget"));
		return;
	}

	// Configure the HoverItem
	GlobalHoverItem->SetTileSize(TileSize);
	GlobalHoverItem->SetSizeMultiplier(SizeMultiplier);
	GlobalHoverItem->SetItemViewModel(ItemVM);
	GlobalHoverItem->SetPreviousGridIndex(SourceSlotIndex);

	// Set as mouse cursor
	PC->SetMouseCursorWidget(EMouseCursor::Default, GlobalHoverItem.Get());

	UE_LOG(LogTemp, Log, TEXT("InventoryStatics::PickUpItemWithConfig: Created HoverItem for '%s' (TileSize=%.1f, Multiplier=%.1f)"),
		*ItemVM->GetDisplayName().ToString(), TileSize, SizeMultiplier);
}

void UInv_InventoryStatics::ClearPickedUpItem(UObject* WorldContext)
{
	// Clear SelectionVM's picked up item
	if (UInv_SelectionVM* Selection = GetLocalSelectionVM(WorldContext))
	{
		Selection->ClearPickedUpItem();
	}

	// Clear and destroy HoverItem widget
	if (GlobalHoverItem.IsValid())
	{
		GlobalHoverItem->Clear();
		GlobalHoverItem->RemoveFromParent();
		GlobalHoverItem.Reset();
	}

	// Restore default cursor
	if (APlayerController* PC = UGameplayStatics::GetPlayerController(WorldContext, 0))
	{
		PC->SetMouseCursorWidget(EMouseCursor::Default, nullptr);
	}
}

bool UInv_InventoryStatics::HasPickedUpItem(UObject* WorldContext)
{
	if (UInv_SelectionVM* Selection = GetLocalSelectionVM(WorldContext))
	{
		return Selection->HasPickedUpItem();
	}
	return false;
}

UInv_HoverItem* UInv_InventoryStatics::GetGlobalHoverItem()
{
	return GlobalHoverItem.Get();
}

void UInv_InventoryStatics::SetGlobalHoverItem(UInv_HoverItem* InHoverItem)
{
	GlobalHoverItem = InHoverItem;
}
