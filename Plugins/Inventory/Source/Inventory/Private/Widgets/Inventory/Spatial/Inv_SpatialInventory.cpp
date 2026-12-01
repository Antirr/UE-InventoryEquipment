#include "Widgets/Inventory/Spatial/Inv_SpatialInventory.h"

#include "Inventory.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "EquipmentManagement/Inv_EquipmentComponent.h"
#include "InventoryManagement/Components/Inv_InventoryComponent.h"
#include "InventoryManagement/Utils/Inv_InventoryStatics.h"
#include "Items/Inv_InventoryItem.h"
#include "Items/Components/Inv_ItemComponent.h"
#include "Items/Fragments/Inv_ItemFragment.h"
#include "Items/Inv_ItemTags.h"
#include "ViewModels/Inv_GridSlotVM.h"
#include "ViewModels/Inv_InventoryVM.h"
#include "ViewModels/Inv_ItemVM.h"
#include "ViewModels/Inv_SelectionVM.h"
#include "ViewModels/Inv_ItemContainerVM.h"
#include "Widgets/Inventory/GridSlots/Inv_EquippedGridSlot.h"
#include "Widgets/Inventory/HoverItem/Inv_HoverItem.h"
#include "Widgets/Inventory/SlottedItems/Inv_SlottedItem.h"
#include "Widgets/Inventory/Spatial/Inv_InventoryGrid.h"
#include "Widgets/ItemDescription/Inv_ItemDescription.h"

void UInv_SpatialInventory::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	// Bind category button click handlers
	Button_Weapons->OnClicked.AddDynamic(this, &ThisClass::OnWeaponsClicked);
	Button_Armors->OnClicked.AddDynamic(this, &ThisClass::OnArmorsClicked);
	Button_Consumables->OnClicked.AddDynamic(this, &ThisClass::OnConsumablesClicked);
	Button_Resources->OnClicked.AddDynamic(this, &ThisClass::OnResourcesClicked);

	// Set up the single inventory grid
	if (InventoryGrid)
	{
		InventoryGrid->SetOwningCanvas(CanvasPanel);
	}

	// Initialize local ViewModels (SelectionVM)
	InitializeViewModels();

	// Collect equipped grid slots
	WidgetTree->ForEachWidget([this](UWidget* Widget)
	{
		if (UInv_EquippedGridSlot* EquippedGridSlot = Cast<UInv_EquippedGridSlot>(Widget); IsValid(EquippedGridSlot))
		{
			EquippedGridSlots.Add(EquippedGridSlot);
			EquippedGridSlot->OnEquippedSlotClicked.AddDynamic(this, &ThisClass::EquippedGridSlotClicked);
		}
	});
}

void UInv_SpatialInventory::SetInventoryViewModel(UInv_InventoryVM* InViewModel)
{
	Super::SetInventoryViewModel(InViewModel);

	UE_LOG(LogTemp, Log, TEXT("SpatialInventory::SetInventoryViewModel - ViewModel: %s"),
		InViewModel ? *InViewModel->GetName() : TEXT("NULL"));

	if (!InventoryViewModel)
	{
		return;
	}

	// Build category order based on available containers
	BuildCategoryOrder();

	// Default to first category (Weapons)
	if (CategoryOrder.Num() > 0)
	{
		FilterInventoryFor(CategoryOrder[0]);
	}

	// Sync grid with existing items
	if (InventoryGrid)
	{
		InventoryGrid->SyncExistingItems();
	}
}

// ============================================
// CommonActivatableWidget Overrides
// ============================================

void UInv_SpatialInventory::NativeOnDeactivated()
{
	// Hide any item descriptions immediately before fading out
	if (IsValid(ItemDescription))
	{
		ItemDescription->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (IsValid(EquippedItemDescription))
	{
		EquippedItemDescription->SetVisibility(ESlateVisibility::Collapsed);
	}

	// Clear any pending timers
	if (APlayerController* PC = GetOwningPlayer())
	{
		PC->GetWorldTimerManager().ClearTimer(DescriptionTimer);
		PC->GetWorldTimerManager().ClearTimer(EquippedDescriptionTimer);
	}

	// Tell grid to clean up hover items
	if (IsValid(InventoryGrid))
	{
		InventoryGrid->OnHide();
	}

	Super::NativeOnDeactivated();
}

UWidget* UInv_SpatialInventory::NativeGetDesiredFocusTarget() const
{
	// Return the first category button as the initial focus target
	if (Button_Weapons)
	{
		return Button_Weapons;
	}
	return nullptr;
}

void UInv_SpatialInventory::HandleBackAction()
{
	// If holding an item, put it back first
	if (HasHoveredItem() && IsValid(InventoryGrid))
	{
		InventoryGrid->DropItem();
		return;
	}

	// Otherwise, close the inventory
	Super::HandleBackAction();
}

FReply UInv_SpatialInventory::NativeOnPreviewMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	// Let events flow through to child widgets (GridSlots, EquippedGridSlots, etc.)
	// Each slot type handles its own click behavior
	// If no slot handles the click, NativeOnMouseButtonDown will catch it and drop the item
	return Super::NativeOnPreviewMouseButtonDown(InGeometry, InMouseEvent);
}

FReply UInv_SpatialInventory::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	// This is called AFTER children have had a chance to handle the event
	// If we reach here with a hover item, no GridSlot consumed the click - drop the item
	if (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton && HasHoveredItem() && IsValid(InventoryGrid))
	{
		InventoryGrid->DropItem();
		return FReply::Handled();
	}

	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

// ============================================
// Category Navigation
// ============================================

void UInv_SpatialInventory::NavigateToPreviousCategory()
{
	if (CategoryOrder.Num() == 0) return;

	int32 CurrentIndex = CategoryOrder.IndexOfByKey(ActiveCategoryTag);
	if (CurrentIndex == INDEX_NONE)
	{
		CurrentIndex = 0;
	}

	// Wrap around to last category if at first
	const int32 NewIndex = (CurrentIndex - 1 + CategoryOrder.Num()) % CategoryOrder.Num();
	FilterInventoryFor(CategoryOrder[NewIndex]);
}

void UInv_SpatialInventory::NavigateToNextCategory()
{
	if (CategoryOrder.Num() == 0) return;

	int32 CurrentIndex = CategoryOrder.IndexOfByKey(ActiveCategoryTag);
	if (CurrentIndex == INDEX_NONE)
	{
		CurrentIndex = 0;
	}

	// Wrap around to first category if at last
	const int32 NewIndex = (CurrentIndex + 1) % CategoryOrder.Num();
	FilterInventoryFor(CategoryOrder[NewIndex]);
}

void UInv_SpatialInventory::FilterInventoryFor(const FGameplayTag& CategoryTag)
{
	if (!InventoryViewModel)
	{
		UE_LOG(LogTemp, Warning, TEXT("FilterInventoryFor: InventoryViewModel is null!"));
		return;
	}

	UE_LOG(LogTemp, Log, TEXT("FilterInventoryFor: Switching to category %s"), *CategoryTag.ToString());

	ActiveCategoryTag = CategoryTag;

	// Single container mode: filter items within the container
	UInv_ItemContainerVM* Container = InventoryViewModel->GetItemContainer();
	if (Container)
	{
		UE_LOG(LogTemp, Log, TEXT("FilterInventoryFor: Applying category filter"));

		// Ensure grid is bound to the container first
		if (InventoryGrid && InventoryGrid->GetContainerVM() != Container)
		{
			InventoryGrid->SetContainerVM(Container);
		}

		// Use grid's SetCategoryTag which applies filter AND refreshes display
		if (InventoryGrid)
		{
			InventoryGrid->SetCategoryTag(CategoryTag);
		}
		else
		{
			// Fallback if no grid - just apply to container
			Container->SetCategoryFilter(CategoryTag);
		}

		// Update SelectionVM
		if (SelectionVM)
		{
			SelectionVM->SetActiveContainer(Container);
		}
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("FilterInventoryFor: No container available!"));
	}

	// Update button enabled states
	UpdateCategoryButtonStates();
}

UButton* UInv_SpatialInventory::GetButtonForCategoryTag(const FGameplayTag& CategoryTag) const
{
	if (CategoryTag.MatchesTag(Inventory::Item::Weapon))
	{
		return Button_Weapons;
	}
	if (CategoryTag.MatchesTag(Inventory::Item::Armor))
	{
		return Button_Armors;
	}
	if (CategoryTag.MatchesTag(Inventory::Item::Consumable))
	{
		return Button_Consumables;
	}
	if (CategoryTag.MatchesTag(Inventory::Item::Resource))
	{
		return Button_Resources;
	}
	return nullptr;
}

void UInv_SpatialInventory::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (!IsValid(ItemDescription)) return;
	SetItemDescriptionSizeAndPosition(ItemDescription, CanvasPanel);
	SetEquippedItemDescriptionSizeAndPosition(ItemDescription, EquippedItemDescription, CanvasPanel);
}

void UInv_SpatialInventory::SetItemDescriptionSizeAndPosition(UInv_ItemDescription* Description, UCanvasPanel* Canvas) const
{
	if (!IsValid(Description) || !IsValid(Canvas))
	{
		return;
	}

	// Only position if visible
	if (Description->GetVisibility() == ESlateVisibility::Collapsed || Description->GetVisibility() == ESlateVisibility::Hidden)
	{
		return;
	}

	UCanvasPanelSlot* ItemDescriptionCPanelSlot = UWidgetLayoutLibrary::SlotAsCanvasSlot(Description);
	if (!IsValid(ItemDescriptionCPanelSlot))
	{
		UE_LOG(LogInv, Warning, TEXT("SetItemDescriptionSizeAndPosition - No canvas slot for ItemDescription"));
		return;
	}

	const FVector2D ItemDescriptionSize = Description->GetBoxSize();
	ItemDescriptionCPanelSlot->SetSize(ItemDescriptionSize);

	FVector2D ClampedPosition = UInv_WidgetUtils::GetClampedWidgetPosition(
		UInv_WidgetUtils::GetWidgetSize(Canvas),
		ItemDescriptionSize,
		UWidgetLayoutLibrary::GetMousePositionOnViewport(GetOwningPlayer()));

	ItemDescriptionCPanelSlot->SetPosition(ClampedPosition);
}

void UInv_SpatialInventory::SetEquippedItemDescriptionSizeAndPosition(UInv_ItemDescription* Description, UInv_ItemDescription* EquippedDescription, UCanvasPanel* Canvas) const
{
	UCanvasPanelSlot* ItemDescriptionCanvasPanelSlot = UWidgetLayoutLibrary::SlotAsCanvasSlot(Description);
	UCanvasPanelSlot* EquippedItemDescriptionCanvasPanelSlot = UWidgetLayoutLibrary::SlotAsCanvasSlot(EquippedDescription);
	if (!IsValid(ItemDescriptionCanvasPanelSlot) || !IsValid(EquippedItemDescriptionCanvasPanelSlot)) return;

	const FVector2D ItemDescriptionSize = Description->GetBoxSize();
	const FVector2D EquippedItemDescriptionSize = EquippedDescription->GetBoxSize();

	FVector2D ClampedPosition = UInv_WidgetUtils::GetClampedWidgetPosition(
		UInv_WidgetUtils::GetWidgetSize(Canvas),
		ItemDescriptionSize,
		UWidgetLayoutLibrary::GetMousePositionOnViewport(GetOwningPlayer()));
	ClampedPosition.X -= EquippedItemDescriptionSize.X;

	EquippedItemDescriptionCanvasPanelSlot->SetSize(EquippedItemDescriptionSize);
	EquippedItemDescriptionCanvasPanelSlot->SetPosition(ClampedPosition);
}

bool UInv_SpatialInventory::CanEquipHoverItem(UInv_EquippedGridSlot* EquippedGridSlot, const FGameplayTag& EquipmentTypeTag) const
{
	if (!IsValid(EquippedGridSlot) || EquippedGridSlot->HasEquippedItem()) return false;
	UInv_HoverItem* HoverItem = GetHoverItem();
	if (!IsValid(HoverItem)) return false;

	UInv_InventoryItem* HeldItem = HoverItem->GetInventoryItem();
	if (!HasHoveredItem() || !IsValid(HeldItem) || HoverItem->IsStackable())
	{
		return false;
	}

	// Check if item has equipment fragment with matching type (using ItemType)
	const FInv_EquipmentFragment* EquipFragment = HeldItem->GetItemManifest().GetFragmentOfType<FInv_EquipmentFragment>();
	return EquipFragment != nullptr && HeldItem->GetItemManifest().GetItemType().MatchesTag(EquipmentTypeTag);
}

UInv_EquippedGridSlot* UInv_SpatialInventory::FindSlotWithEquippedItem(UInv_InventoryItem* EquippedItem) const
{
	auto* FoundEquippedGridSlot = EquippedGridSlots.FindByPredicate([Item = EquippedItem](const UInv_EquippedGridSlot* GridSlot)
	{
		return GridSlot->GetEquippedInventoryItem() == Item;
	});
	return FoundEquippedGridSlot ? *FoundEquippedGridSlot : nullptr;
}

void UInv_SpatialInventory::ClearSlotOfItem(UInv_EquippedGridSlot* EquippedGridSlot)
{
	if (IsValid(EquippedGridSlot))
	{
		EquippedGridSlot->SetEquippedSlottedItem(nullptr);
		// Update slot state to unoccupied
		if (UInv_GridSlotVM* SlotVM = EquippedGridSlot->GetViewModel())
		{
			SlotVM->SetSlotState(EInv_GridSlotState::Unoccupied);
		}
	}
}

void UInv_SpatialInventory::RemoveEquippedSlottedItem(UInv_SlottedItem* SlottedItem)
{
	if (!IsValid(SlottedItem)) return;

	if (SlottedItem->OnSlottedItemClicked.IsAlreadyBound(this, &ThisClass::EquippedSlottedItemClicked))
	{
		SlottedItem->OnSlottedItemClicked.RemoveDynamic(this, &ThisClass::EquippedSlottedItemClicked);
	}
	SlottedItem->RemoveFromParent();
}

void UInv_SpatialInventory::MakeEquippedSlottedItem(UInv_SlottedItem* OldSlottedItem, UInv_EquippedGridSlot* EquippedGridSlot, UInv_InventoryItem* ItemToEquip)
{
	if (!IsValid(EquippedGridSlot)) return;

	UInv_SlottedItem* SlottedItem = EquippedGridSlot->OnItemEquipped(
		ItemToEquip,
		EquippedGridSlot->GetEquipmentTypeTag(),
		UInv_InventoryStatics::GetInventoryWidget(GetOwningPlayer())->GetTileSize());
	if (IsValid(SlottedItem)) SlottedItem->OnSlottedItemClicked.AddDynamic(this, &ThisClass::EquippedSlottedItemClicked);

	EquippedGridSlot->SetEquippedSlottedItem(SlottedItem);
}

void UInv_SpatialInventory::BroadcastSlotClickedDelegates(UInv_InventoryItem* ItemToEquip, UInv_InventoryItem* ItemToUnequip) const
{
	// Get EquipmentComponent from PlayerController
	UInv_EquipmentComponent* EquipmentComponent = GetOwningPlayer()->FindComponentByClass<UInv_EquipmentComponent>();
	if (!EquipmentComponent)
	{
		UE_LOG(LogInv, Warning, TEXT("BroadcastSlotClickedDelegates: No EquipmentComponent found"));
		return;
	}

	// Get EquipmentFragment to determine slot type
	if (ItemToEquip)
	{
		const FInv_EquipmentFragment* EquipFrag = ItemToEquip->GetItemManifest().GetFragmentOfType<FInv_EquipmentFragment>();
		if (EquipFrag)
		{
			FGameplayTag EquipType = ItemToEquip->GetItemManifest().GetItemType();
			FInv_EquipSlotKey SlotKey = FInv_EquipSlotKey::Make(EquipType, 0);
			EquipmentComponent->Server_EquipItemToSlot(ItemToEquip, SlotKey);
		}
	}

	if (ItemToUnequip)
	{
		FGameplayTag EquipType = ItemToUnequip->GetItemManifest().GetItemType();
		FInv_EquipSlotKey SlotKey = FInv_EquipSlotKey::Make(EquipType, 0);
		EquipmentComponent->Server_UnequipItemFromSlot(SlotKey);
	}
}

FInv_SlotAvailabilityResult UInv_SpatialInventory::HasRoomForItem(UInv_ItemComponent* ItemComponent) const
{
	if (!IsValid(InventoryGrid))
	{
		UE_LOG(LogInv, Error, TEXT("InventoryGrid is invalid"));
		return FInv_SlotAvailabilityResult();
	}
	return InventoryGrid->HasRoomForItem(ItemComponent);
}

void UInv_SpatialInventory::OnItemHovered(UInv_InventoryItem* Item)
{
	if (!IsValid(Item))
	{
		UE_LOG(LogInv, Warning, TEXT("OnItemHovered: Item is invalid, ignoring"));
		return;
	}

	// Check if we're already hovering this item AND the description is visible
	// Only skip if both conditions are true - if description is not visible, we need to show it
	// (handles case where item was auto-selected on inventory open but description not shown)
	if (SelectionVM)
	{
		UInv_ItemVM* CurrentSelectedItem = SelectionVM->SelectedItem;
		bool bDescriptionVisible = IsValid(ItemDescription) && ItemDescription->GetVisibility() != ESlateVisibility::Collapsed;

		if (CurrentSelectedItem && CurrentSelectedItem->GetInventoryItem() == Item && bDescriptionVisible)
		{
			UE_LOG(LogInv, Verbose, TEXT("OnItemHovered: Already hovering %s with visible description, skipping"), *Item->GetName());
			return;
		}
	}

	UE_LOG(LogInv, Log, TEXT("OnItemHovered: Starting hover for %s"), *Item->GetName());

	// Update SelectionVM with the new selected item
	UInv_ItemVM* ItemVM = Item->GetItemVM();
	if (SelectionVM && ItemVM)
	{
		SelectionVM->SetSelectedItem(ItemVM);
	}

	// Clear any pending timers
	if (APlayerController* PC = GetOwningPlayer())
	{
		PC->GetWorldTimerManager().ClearTimer(DescriptionTimer);
		PC->GetWorldTimerManager().ClearTimer(EquippedDescriptionTimer);
	}

	// Use weak pointer to avoid crash if item is destroyed before timer fires
	TWeakObjectPtr<UInv_InventoryItem> WeakItem = Item;

	UE_LOG(LogInv, Log, TEXT("OnItemHovered: Setting timer for %.2fs delay"), DescriptionTimerDelay);

	FTimerDelegate DescriptionTimerDelegate;
	DescriptionTimerDelegate.BindLambda([this, WeakItem]()
	{
		UE_LOG(LogInv, Log, TEXT("OnItemHovered Timer: Fired"));

		// Validate item still exists
		UInv_InventoryItem* HoveredItem = WeakItem.Get();
		if (!IsValid(HoveredItem))
		{
			UE_LOG(LogInv, Warning, TEXT("OnItemHovered Timer: HoveredItem no longer valid, aborting"));
			return;
		}

		// Check if user has moved to a different item or unhovered entirely via SelectionVM
		if (SelectionVM)
		{
			UInv_ItemVM* CurrentSelected = SelectionVM->SelectedItem;
			if (!CurrentSelected || CurrentSelected->GetInventoryItem() != HoveredItem)
			{
				UE_LOG(LogInv, Log, TEXT("OnItemHovered Timer: Selected item changed, aborting"));
				return;
			}
		}

		// Get or create the ItemDescription widget (only create here, during actual hover)
		UInv_ItemDescription* Description = GetItemDescription();
		if (!IsValid(Description))
		{
			UE_LOG(LogInv, Error, TEXT("OnItemHovered Timer: ItemDescription no longer valid, aborting"));
			return;
		}

		UInv_ItemVM* ItemVM = HoveredItem->GetItemVM();
		if (!ItemVM)
		{
			UE_LOG(LogInv, Error, TEXT("OnItemHovered Timer: ItemVM is null for item %s, aborting"), *HoveredItem->GetName());
			return;
		}

		UE_LOG(LogInv, Log, TEXT("OnItemHovered Timer: Calling SetItemVM for %s"), *HoveredItem->GetName());

		// Set the ItemVM first, then make visible
		Description->SetItemVM(ItemVM);

		UE_LOG(LogInv, Log, TEXT("OnItemHovered Timer: Setting ItemDescription visible (HitTestInvisible)"));
		Description->SetVisibility(ESlateVisibility::HitTestInvisible);

		UE_LOG(LogInv, Log, TEXT("OnItemHovered Timer: Setting EquippedDescription timer for %.2fs delay"), EquippedDescriptionTimerDelay);

		FTimerDelegate EquippedDescriptionTimerDelegate;
		EquippedDescriptionTimerDelegate.BindUObject(this, &ThisClass::ShowEquippedItemDescription, WeakItem);
		GetOwningPlayer()->GetWorldTimerManager().SetTimer(EquippedDescriptionTimer, EquippedDescriptionTimerDelegate, EquippedDescriptionTimerDelay, false);
	});

	GetOwningPlayer()->GetWorldTimerManager().SetTimer(DescriptionTimer, DescriptionTimerDelegate, DescriptionTimerDelay, false);
}

void UInv_SpatialInventory::OnItemUnhovered()
{
	UE_LOG(LogInv, Log, TEXT("OnItemUnhovered: Called (was hovering: %s)"),
		(SelectionVM && SelectionVM->SelectedItem) ? *SelectionVM->SelectedItem->GetDisplayName().ToString() : TEXT("None"));

	// Clear the selection in SelectionVM
	if (SelectionVM)
	{
		SelectionVM->SetSelectedItem(nullptr);
	}

	// Clear timers first
	if (APlayerController* PC = GetOwningPlayer())
	{
		PC->GetWorldTimerManager().ClearTimer(DescriptionTimer);
		PC->GetWorldTimerManager().ClearTimer(EquippedDescriptionTimer);
	}

	// Only collapse ItemDescription if it exists - DO NOT create it here
	if (IsValid(ItemDescription))
	{
		UE_LOG(LogInv, Log, TEXT("OnItemUnhovered: Collapsing ItemDescription"));
		ItemDescription->SetVisibility(ESlateVisibility::Collapsed);
	}

	// Only collapse EquippedItemDescription if it exists - DO NOT create it here
	if (IsValid(EquippedItemDescription))
	{
		UE_LOG(LogInv, Log, TEXT("OnItemUnhovered: Collapsing EquippedItemDescription"));
		EquippedItemDescription->SetVisibility(ESlateVisibility::Collapsed);
	}

	UE_LOG(LogInv, Log, TEXT("OnItemUnhovered: Complete"));
}

bool UInv_SpatialInventory::HasHoveredItem() const
{
	// Check global hover item from InventoryStatics
	UInv_HoverItem* GlobalHover = UInv_InventoryStatics::GetGlobalHoverItem();
	return IsValid(GlobalHover) && GlobalHover->HasValidItem();
}

UInv_HoverItem* UInv_SpatialInventory::GetHoverItem() const
{
	// Use the centralized GlobalHoverItem from InventoryStatics
	return UInv_InventoryStatics::GetGlobalHoverItem();
}

float UInv_SpatialInventory::GetTileSize() const
{
	return IsValid(InventoryGrid) ? InventoryGrid->GetTileSize() : 0.f;
}

void UInv_SpatialInventory::ShowEquippedItemDescription(TWeakObjectPtr<UInv_InventoryItem> WeakItem)
{
	UE_LOG(LogInv, Log, TEXT("ShowEquippedItemDescription: Timer fired"));

	// Validate the item still exists
	UInv_InventoryItem* Item = WeakItem.Get();
	if (!IsValid(Item))
	{
		UE_LOG(LogInv, Log, TEXT("ShowEquippedItemDescription: Item no longer valid, aborting"));
		return;
	}

	const auto& Manifest = Item->GetItemManifest();
	const FInv_EquipmentFragment* EquipmentFragment = Manifest.GetFragmentOfType<FInv_EquipmentFragment>();
	if (!EquipmentFragment)
	{
		UE_LOG(LogInv, Log, TEXT("ShowEquippedItemDescription: Item has no EquipmentFragment, aborting (not equipment)"));
		return;
	}

	// Use ItemType for comparison instead of EquipmentFragment's type
	const FGameplayTag HoveredEquipmentType = Manifest.GetItemType();
	UE_LOG(LogInv, Log, TEXT("ShowEquippedItemDescription: Hovered item equipment type: %s"), *HoveredEquipmentType.ToString());

	// Check if the hovered item is already equipped (don't show comparison with itself)
	auto EquippedGridSlot = EquippedGridSlots.FindByPredicate([Item](const UInv_EquippedGridSlot* GridSlot)
	{
		return GridSlot->GetEquippedInventoryItem() == Item;
	});
	if (EquippedGridSlot != nullptr)
	{
		UE_LOG(LogInv, Log, TEXT("ShowEquippedItemDescription: Hovered item is already equipped, aborting (no self-comparison)"));
		return;
	}

	// Find an equipped item of the same equipment type to compare against
	auto FoundEquippedSlot = EquippedGridSlots.FindByPredicate([HoveredEquipmentType](const UInv_EquippedGridSlot* GridSlot)
	{
		if (!GridSlot)
		{
			return false;
		}
		UInv_InventoryItem* SlotItem = GridSlot->GetEquippedInventoryItem();
		if (!IsValid(SlotItem))
		{
			return false;
		}
		const FInv_EquipmentFragment* SlotEquipFragment = SlotItem->GetItemManifest().GetFragmentOfType<FInv_EquipmentFragment>();
		return SlotEquipFragment && SlotItem->GetItemManifest().GetItemType() == HoveredEquipmentType;
	});
	UInv_EquippedGridSlot* EquippedSlot = FoundEquippedSlot ? *FoundEquippedSlot : nullptr;
	if (!IsValid(EquippedSlot))
	{
		UE_LOG(LogInv, Log, TEXT("ShowEquippedItemDescription: No equipped item of type %s found, aborting"), *HoveredEquipmentType.ToString());
		return;
	}

	UInv_InventoryItem* EquippedItem = EquippedSlot->GetEquippedInventoryItem();
	if (!IsValid(EquippedItem))
	{
		UE_LOG(LogInv, Log, TEXT("ShowEquippedItemDescription: EquippedSlot has no valid item, aborting"));
		return;
	}

	UE_LOG(LogInv, Log, TEXT("ShowEquippedItemDescription: Found equipped item %s for comparison"), *EquippedItem->GetName());

	UInv_ItemDescription* EquippedDescriptionWidget = GetEquippedItemDescription();

	UE_LOG(LogInv, Log, TEXT("ShowEquippedItemDescription: Showing EquippedItemDescription"));
	EquippedDescriptionWidget->Collapse();
	EquippedDescriptionWidget->SetVisibility(ESlateVisibility::HitTestInvisible);
	EquippedDescriptionWidget->SetItemVM(EquippedItem->GetItemVM());
}

UInv_ItemDescription* UInv_SpatialInventory::GetItemDescription()
{
	if (!IsValid(ItemDescription))
	{
		UE_LOG(LogInv, Log, TEXT("GetItemDescription: ItemDescription not valid, creating new one"));

		if (!ItemDescriptionClass)
		{
			UE_LOG(LogInv, Error, TEXT("GetItemDescription: ItemDescriptionClass is not set!"));
			return nullptr;
		}
		if (!IsValid(CanvasPanel))
		{
			UE_LOG(LogInv, Error, TEXT("GetItemDescription: CanvasPanel is null!"));
			return nullptr;
		}

		ItemDescription = CreateWidget<UInv_ItemDescription>(GetOwningPlayer(), ItemDescriptionClass);
		if (!IsValid(ItemDescription))
		{
			UE_LOG(LogInv, Error, TEXT("GetItemDescription: Failed to create ItemDescription widget!"));
			return nullptr;
		}

		UE_LOG(LogInv, Log, TEXT("GetItemDescription: Created %s, adding to canvas"), *ItemDescription->GetName());
		CanvasPanel->AddChild(ItemDescription);

		// Start collapsed, will be shown when item is hovered
		ItemDescription->SetVisibility(ESlateVisibility::Collapsed);

		UE_LOG(LogInv, Log, TEXT("GetItemDescription: Widget created and collapsed"));
	}
	return ItemDescription;
}

UInv_ItemDescription* UInv_SpatialInventory::GetEquippedItemDescription()
{
	if (!IsValid(EquippedItemDescription))
	{
		UE_LOG(LogInv, Log, TEXT("GetEquippedItemDescription: Creating new EquippedItemDescription"));
		EquippedItemDescription = CreateWidget<UInv_ItemDescription>(GetOwningPlayer(), EquippedItemDescriptionClass);
		CanvasPanel->AddChild(EquippedItemDescription);
		EquippedItemDescription->SetVisibility(ESlateVisibility::Collapsed);
		UE_LOG(LogInv, Log, TEXT("GetEquippedItemDescription: Created %s, added to canvas and collapsed"), *EquippedItemDescription->GetName());
	}
	return EquippedItemDescription;
}

void UInv_SpatialInventory::OnWeaponsClicked()
{
	FilterInventoryFor(Inventory::Item::Weapon);
}

void UInv_SpatialInventory::OnArmorsClicked()
{
	FilterInventoryFor(Inventory::Item::Armor);
}

void UInv_SpatialInventory::OnConsumablesClicked()
{
	FilterInventoryFor(Inventory::Item::Consumable);
}

void UInv_SpatialInventory::OnResourcesClicked()
{
	FilterInventoryFor(Inventory::Item::Resource);
}

void UInv_SpatialInventory::EquippedGridSlotClicked(UInv_EquippedGridSlot* EquippedGridSlot, const FGameplayTag& EquipmentTypeTag)
{
	if (!CanEquipHoverItem(EquippedGridSlot, EquipmentTypeTag)) return;

	UInv_HoverItem* HoverItem = GetHoverItem();
	const float TileSize = UInv_InventoryStatics::GetInventoryWidget(GetOwningPlayer())->GetTileSize();
	UInv_SlottedItem* SlottedItem = EquippedGridSlot->OnItemEquipped(HoverItem->GetInventoryItem(), EquipmentTypeTag, TileSize);

	SlottedItem->OnSlottedItemClicked.AddDynamic(this, &ThisClass::EquippedSlottedItemClicked);

	// Use EquipmentComponent for equipment RPCs
	UInv_EquipmentComponent* EquipmentComponent = GetOwningPlayer()->FindComponentByClass<UInv_EquipmentComponent>();
	if (EquipmentComponent)
	{
		UInv_InventoryItem* ItemToEquip = HoverItem->GetInventoryItem();
		FInv_EquipSlotKey SlotKey = FInv_EquipSlotKey::Make(EquipmentTypeTag, 0);
		EquipmentComponent->Server_EquipItemToSlot(ItemToEquip, SlotKey);
	}

	InventoryGrid->ClearHoverItem();
}

void UInv_SpatialInventory::EquippedSlottedItemClicked(UInv_SlottedItem* SlottedItem)
{
	UInv_InventoryStatics::ItemUnHovered(GetOwningPlayer());

	// Check if we already have a picked up item via GlobalHoverItem
	UInv_HoverItem* GlobalHover = UInv_InventoryStatics::GetGlobalHoverItem();
	if (IsValid(GlobalHover) && GlobalHover->HasValidItem()) return;

	UInv_InventoryItem* ItemToEquip = IsValid(GlobalHover) ? GlobalHover->GetInventoryItem() : nullptr;
	UInv_InventoryItem* ItemToUnequip = SlottedItem->GetInventoryItem();

	// Get ItemVM for the item we're unequipping
	UInv_ItemVM* ItemVMToUnequip = SlottedItem->GetItemViewModel();

	UInv_EquippedGridSlot* EquippedGridSlot = FindSlotWithEquippedItem(ItemToUnequip);
	ClearSlotOfItem(EquippedGridSlot);

	// Use centralized pickup system instead of InventoryGrid->AssignHoverItem
	if (ItemVMToUnequip)
	{
		UInv_InventoryStatics::PickUpItem(this, ItemVMToUnequip, INDEX_NONE);
	}

	RemoveEquippedSlottedItem(SlottedItem);

	MakeEquippedSlottedItem(SlottedItem, EquippedGridSlot, ItemToEquip);

	BroadcastSlotClickedDelegates(ItemToEquip, ItemToUnequip);
}

void UInv_SpatialInventory::UpdateCategoryButtonStates()
{
	// Enable all buttons, then disable the active one
	Button_Weapons->SetIsEnabled(true);
	Button_Armors->SetIsEnabled(true);
	Button_Consumables->SetIsEnabled(true);
	Button_Resources->SetIsEnabled(true);

	UButton* ActiveButton = GetButtonForCategoryTag(ActiveCategoryTag);
	if (ActiveButton)
	{
		ActiveButton->SetIsEnabled(false);
	}
}

void UInv_SpatialInventory::InitializeViewModels()
{
	// Get shared SelectionVM from UIManager (same instance used by SlottedItems)
	SelectionVM = UInv_InventoryStatics::GetLocalSelectionVM(this);

	// Bind to selection changes to manage ItemDescription visibility
	if (SelectionVM)
	{
		SelectionVM->OnLocalSelectionChanged.AddDynamic(this, &ThisClass::OnSelectionChanged);
	}
}

void UInv_SpatialInventory::BuildCategoryOrder()
{
	// Build the category order for LB/RB navigation
	// Single container mode: provide all category tags for filtering
	CategoryOrder.Empty();

	CategoryOrder.Add(Inventory::Item::Weapon);
	CategoryOrder.Add(Inventory::Item::Armor);
	CategoryOrder.Add(Inventory::Item::Consumable);
	CategoryOrder.Add(Inventory::Item::Resource);
}

void UInv_SpatialInventory::OnSelectionChanged(UInv_ItemVM* SelectedItemVM, UInv_GridSlotVM* SelectedSlotVM)
{
	// Only respond to selection changes if we're actually visible
	if (!IsActivated())
	{
		return;
	}

	// Clear any pending timers first
	if (APlayerController* PC = GetOwningPlayer())
	{
		PC->GetWorldTimerManager().ClearTimer(DescriptionTimer);
		PC->GetWorldTimerManager().ClearTimer(EquippedDescriptionTimer);
	}

	// Don't show description if item is currently picked up (being dragged)
	if (SelectionVM && SelectionVM->HasPickedUpItem())
	{
		// Hide any visible descriptions when dragging
		if (IsValid(ItemDescription))
		{
			ItemDescription->SetVisibility(ESlateVisibility::Collapsed);
		}
		if (IsValid(EquippedItemDescription))
		{
			EquippedItemDescription->SetVisibility(ESlateVisibility::Collapsed);
		}
		return;
	}

	if (SelectedItemVM)
	{
		// Item selected - start timer to show description
		UE_LOG(LogInv, Log, TEXT("OnSelectionChanged: Item selected - %s, starting timer"), *SelectedItemVM->GetDisplayName().ToString());

		TWeakObjectPtr<UInv_ItemVM> WeakItemVM = SelectedItemVM;

		FTimerDelegate DescriptionTimerDelegate;
		DescriptionTimerDelegate.BindLambda([this, WeakItemVM]()
		{
			UInv_ItemVM* ItemVM = WeakItemVM.Get();
			if (!ItemVM)
			{
				UE_LOG(LogInv, Warning, TEXT("OnSelectionChanged Timer: ItemVM no longer valid"));
				return;
			}

			// Verify this is still the selected item
			if (!SelectionVM || SelectionVM->SelectedItem != ItemVM)
			{
				UE_LOG(LogInv, Log, TEXT("OnSelectionChanged Timer: Selection changed, aborting"));
				return;
			}

			// Get or create the ItemDescription widget
			UInv_ItemDescription* Description = GetItemDescription();
			if (!IsValid(Description))
			{
				return;
			}

			UE_LOG(LogInv, Log, TEXT("OnSelectionChanged Timer: Showing ItemDescription for %s"), *ItemVM->GetDisplayName().ToString());
			Description->SetItemVM(ItemVM);
			Description->SetVisibility(ESlateVisibility::HitTestInvisible);

			// Start timer for equipped item comparison
			TWeakObjectPtr<UInv_InventoryItem> WeakItem = ItemVM->GetInventoryItem();
			FTimerDelegate EquippedDescriptionTimerDelegate;
			EquippedDescriptionTimerDelegate.BindUObject(this, &ThisClass::ShowEquippedItemDescription, WeakItem);
			GetOwningPlayer()->GetWorldTimerManager().SetTimer(EquippedDescriptionTimer, EquippedDescriptionTimerDelegate, EquippedDescriptionTimerDelay, false);
		});

		GetOwningPlayer()->GetWorldTimerManager().SetTimer(DescriptionTimer, DescriptionTimerDelegate, DescriptionTimerDelay, false);
	}
	else
	{
		// Selection cleared - hide description
		UE_LOG(LogInv, Log, TEXT("OnSelectionChanged: Selection cleared, hiding ItemDescription"));

		if (IsValid(ItemDescription))
		{
			ItemDescription->SetVisibility(ESlateVisibility::Collapsed);
		}
		if (IsValid(EquippedItemDescription))
		{
			EquippedItemDescription->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
}

