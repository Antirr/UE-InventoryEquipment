#include "InventoryManagement/Components/Inv_InventoryComponent.h"

#include "ViewModels/Inv_InventoryVM.h"
#include "ViewModels/Inv_ItemVM.h"
#include "Widgets/Inventory/InventoryBase/Inv_InventoryBase.h"
#include "Items/Components/Inv_ItemComponent.h"
#include "Items/Inv_InventoryItem.h"
#include "Items/Fragments/Inv_ItemFragment.h"
#include "Items/Manifest/Inv_ItemManifest.h"
#include "Items/Utils/Inv_ItemDataUtils.h"
#include "Types/Inv_GridTypes.h"
#include "Utilities/Inv_CategoryUtils.h"
#include "Net/UnrealNetwork.h"
#include "UI/Inv_UIManagerSubsystem.h"
#include "UI/Inv_UITags.h"
#include "CommonActivatableWidget.h"
#include "Engine/LocalPlayer.h"
#include "TimerManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogInvInventoryComp, Log, All);

UInv_InventoryComponent::UInv_InventoryComponent() : InventoryList(this)
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
	bReplicateUsingRegisteredSubObjectList = true;
	bInventoryOpen = false;
}

void UInv_InventoryComponent::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ThisClass, InventoryList);
}

void UInv_InventoryComponent::BeginPlay()
{
	Super::BeginPlay();

	UE_LOG(LogInvInventoryComp, Log, TEXT("========== InventoryComponent::BeginPlay =========="));
	UE_LOG(LogInvInventoryComp, Log, TEXT("Owner: %s"), GetOwner() ? *GetOwner()->GetName() : TEXT("NULL"));

	OwningController = Cast<APlayerController>(GetOwner());
	checkf(OwningController.IsValid(), TEXT("Inventory Component should have a Player Controller as owner"));

	UE_LOG(LogInvInventoryComp, Log, TEXT("HasAuthority: %s, IsLocalController: %s"),
		GetOwner()->HasAuthority() ? TEXT("true") : TEXT("false"),
		OwningController->IsLocalController() ? TEXT("true") : TEXT("false"));

	// Add default items on server
	if (GetOwner()->HasAuthority())
	{
		AddDefaultItems();
	}

	// Only create UI-related things for local controllers
	if (!OwningController->IsLocalController())
	{
		UE_LOG(LogInvInventoryComp, Log, TEXT("Not local controller - skipping UI setup"));
		return;
	}

	// Create InventoryViewModel immediately - it will track items as they're added
	// and widgets will bind to it when they open
	EnsureViewModelCreated();

	// Pre-create the inventory widget (hidden with Game input mode)
	// This creates it once and caches it - show/hide just toggles visibility and input mode
	if (InventoryMenuClass)
	{
		CreateInventoryWidget();
	}
	else
	{
		UE_LOG(LogInvInventoryComp, Warning, TEXT("No InventoryMenuClass set - inventory menu will not be available"));
	}

	UE_LOG(LogInvInventoryComp, Log, TEXT("========== InventoryComponent::BeginPlay Complete =========="));
}

void UInv_InventoryComponent::CreateInventoryWidget()
{
	if (InventoryMenu)
	{
		return; // Already created
	}

	if (!InventoryMenuClass || !OwningController.IsValid())
	{
		return;
	}

	// Get local player for subsystem access
	ULocalPlayer* LocalPlayer = OwningController->GetLocalPlayer();
	if (!LocalPlayer)
	{
		UE_LOG(LogInvInventoryComp, Warning, TEXT("CreateInventoryWidget: No LocalPlayer found"));
		return;
	}

	// Get UIManagerSubsystem to create widget on proper layer
	UInv_UIManagerSubsystem* UIManager = LocalPlayer->GetSubsystem<UInv_UIManagerSubsystem>();
	if (!UIManager)
	{
		UE_LOG(LogInvInventoryComp, Warning, TEXT("CreateInventoryWidget: UIManagerSubsystem not found"));
		return;
	}

	// Create widget on Overlay layer (starts deactivated - we'll activate when opening)
	// Just get a reference to the widget class, don't show yet
	UCommonActivatableWidget* Widget = UIManager->ShowPersistentWidget(
		InventoryMenuClass,
		InvUITags::Layer_Overlay
	);

	InventoryMenu = Cast<UInv_InventoryBase>(Widget);
	if (InventoryMenu)
	{
		// Set ViewModel once on creation
		InventoryMenu->SetInventoryViewModel(GetInventoryViewModel());

		// Bind to OnInventoryClosed so we can sync bInventoryOpen when user closes via key press
		InventoryMenu->OnInventoryClosed.AddDynamic(this, &UInv_InventoryComponent::OnInventoryWidgetClosed);

		// Immediately hide since we just wanted to pre-create the widget
		UIManager->HidePersistentWidget(InventoryMenuClass);

		UE_LOG(LogInvInventoryComp, Log, TEXT("CreateInventoryWidget: Created %s (pre-created and hidden)"),
			*InventoryMenuClass->GetName());
	}
	else
	{
		UE_LOG(LogInvInventoryComp, Error, TEXT("CreateInventoryWidget: Failed to create inventory widget"));
	}
}

void UInv_InventoryComponent::Server_DropItem_Implementation(UInv_InventoryItem* Item, int32 StackCount)
{
	const int32 NewStackCount = Item->GetTotalStackSize() - StackCount;
	if (NewStackCount <= 0)
	{
		InventoryList.RemoveEntry(Item);
	}
	else
	{
		Item->SetTotalStackSize(NewStackCount);
	}

	SpawnDroppedItem(Item, StackCount);
}

void UInv_InventoryComponent::SpawnDroppedItem(UInv_InventoryItem* Item, int32 StackCount)
{
	const APawn* OwningPawn = OwningController->GetPawn();
	FVector RotatedForward = OwningPawn->GetActorForwardVector();
	RotatedForward = RotatedForward.RotateAngleAxis(FMath::FRandRange(DropSpawnAngleMin, DropSpawnAngleMax), FVector::UpVector);
	FVector SpawnLocation = OwningPawn->GetActorLocation() + RotatedForward * FMath::FRandRange(DropSpawnDistanceMin, DropSpawnDistanceMax);
	SpawnLocation.Z -= RelativeSpawnElevation;
	const FRotator SpawnRotation = FRotator::ZeroRotator;

	FInv_ItemManifest& ItemManifest = Item->GetItemManifestMutable();
	if (FInv_StackableFragment* StackableFragment = ItemManifest.GetFragmentOfTypeMutable<FInv_StackableFragment>())
	{
		StackableFragment->SetStackCount(StackCount);
	}

	// Spawn the pickup actor using the manifest's PickupActorClass
	const TSubclassOf<AActor> PickupClass = ItemManifest.GetPickupActorClass();
	if (!PickupClass)
	{
		UE_LOG(LogInvInventoryComp, Warning, TEXT("SpawnDroppedItem: No PickupActorClass set for item %s"),
			*ItemManifest.GetItemType().ToString());
		return;
	}

	AActor* SpawnedActor = GetWorld()->SpawnActor<AActor>(PickupClass, SpawnLocation, SpawnRotation);
	if (!IsValid(SpawnedActor))
	{
		UE_LOG(LogInvInventoryComp, Warning, TEXT("SpawnDroppedItem: Failed to spawn pickup actor for %s"),
			*ItemManifest.GetItemType().ToString());
		return;
	}

	UInv_ItemComponent* ItemComp = SpawnedActor->FindComponentByClass<UInv_ItemComponent>();
	if (!ItemComp)
	{
		UE_LOG(LogInvInventoryComp, Warning, TEXT("SpawnDroppedItem: Spawned actor has no ItemComponent"));
		SpawnedActor->Destroy();
		return;
	}

	// Transfer the existing InventoryItem to the spawned pickup
	// This preserves all item state (dynamic fragments, timers, etc.)
	Item->SetTotalStackSize(StackCount);
	ItemComp->InitWithInventoryItem(Item);
}

void UInv_InventoryComponent::Server_ConsumeItem_Implementation(UInv_InventoryItem* Item)
{
	const int32 NewStackCount = Item->GetTotalStackSize() - 1;
	if (NewStackCount <= 0)
	{
		InventoryList.RemoveEntry(Item);
	}
	else
	{
		Item->SetTotalStackSize(NewStackCount);
	}

	// Call OnConsume which handles legacy modifiers
	// For GAS integration (AttributeModifiers/AbilityGrants),
	// extend in a derived class or use ConsumableFragment's OnConsume
	if (FInv_ConsumableFragment* ConsumableFragment = Item->GetItemManifestMutable().GetFragmentOfTypeMutable<FInv_ConsumableFragment>())
	{
		ConsumableFragment->OnConsume(OwningController.Get());
	}
}

void UInv_InventoryComponent::ToggleInventoryMenu()
{
	UE_LOG(LogInvInventoryComp, Log, TEXT("ToggleInventoryMenu: bInventoryOpen=%s"),
		bInventoryOpen ? TEXT("true") : TEXT("false"));

	if (bInventoryOpen)
	{
		CloseInventoryMenu();
	}
	else
	{
		OpenInventoryMenu();
	}
	OnInventoryMenuToggled.Broadcast(bInventoryOpen);

	UE_LOG(LogInvInventoryComp, Log, TEXT("ToggleInventoryMenu: Complete - bInventoryOpen=%s"),
		bInventoryOpen ? TEXT("true") : TEXT("false"));
}

void UInv_InventoryComponent::AddRepSubObj(UObject* SubObject)
{
	if (IsUsingRegisteredSubObjectList() && IsReadyForReplication() && IsValid(SubObject))
	{
		AddReplicatedSubObject(SubObject);
	}
}

void UInv_InventoryComponent::OpenInventoryMenu()
{
	if (!OwningController.IsValid()) return;
	if (!InventoryMenuClass) return;

	ULocalPlayer* LocalPlayer = OwningController->GetLocalPlayer();
	if (!LocalPlayer) return;

	UInv_UIManagerSubsystem* UIManager = LocalPlayer->GetSubsystem<UInv_UIManagerSubsystem>();
	if (!UIManager) return;

	// Show the persistent widget - activates it and adds to layer stack
	// Widget was pre-created in CreateInventoryWidget with ViewModel already set
	UIManager->ShowPersistentWidget(InventoryMenuClass, InvUITags::Layer_Overlay);

	bInventoryOpen = true;
	UE_LOG(LogInvInventoryComp, Log, TEXT("OpenInventoryMenu: Activated inventory widget"));
}

void UInv_InventoryComponent::CloseInventoryMenu()
{
	if (!OwningController.IsValid()) return;
	if (!InventoryMenuClass) return;

	ULocalPlayer* LocalPlayer = OwningController->GetLocalPlayer();
	if (!LocalPlayer) return;

	UInv_UIManagerSubsystem* UIManager = LocalPlayer->GetSubsystem<UInv_UIManagerSubsystem>();
	if (!UIManager) return;

	// Hide via UIManager - deactivates widget (removes from stack but preserves instance)
	UIManager->HidePersistentWidget(InventoryMenuClass);

	bInventoryOpen = false;
	UE_LOG(LogInvInventoryComp, Log, TEXT("CloseInventoryMenu: Deactivated inventory widget"));
}

void UInv_InventoryComponent::OnInventoryWidgetClosed()
{
	// Widget closed itself via user input (key press, back action)
	// Sync our state so next toggle opens the menu
	UE_LOG(LogInvInventoryComp, Log, TEXT("OnInventoryWidgetClosed: Widget closed via user input, syncing bInventoryOpen to false"));
	bInventoryOpen = false;
	OnInventoryMenuToggled.Broadcast(bInventoryOpen);
}

void UInv_InventoryComponent::TryAddItem(UInv_ItemComponent* ItemComponent)
{
	UE_LOG(LogInvInventoryComp, Display, TEXT("TryAddItem"));

	// Get manifest from pre-created InventoryItem if available (has manifested fragments),
	// otherwise fall back to ItemComponent's manifest
	UInv_InventoryItem* PreCreatedItem = ItemComponent->GetInventoryItem();
	const FInv_ItemManifest& Manifest = PreCreatedItem
		? PreCreatedItem->GetItemManifest()
		: ItemComponent->GetItemManifest();

	UE_LOG(LogInvInventoryComp, Log, TEXT("TryAddItem: Using %s manifest (fragments: %d)"),
		PreCreatedItem ? TEXT("InventoryItem") : TEXT("ItemComponent"),
		Manifest.GetFragments().Num());

	const FInv_StackableFragment* StackFrag = Manifest.GetFragmentOfType<FInv_StackableFragment>();
	const bool bStackable = StackFrag != nullptr;
	int32 RemainingStacks = bStackable ? StackFrag->GetStackSize() : 1;
	const int32 MaxStackSize = bStackable ? StackFrag->GetMaxStackSize() : 1;

	UE_LOG(LogInvInventoryComp, Log, TEXT("TryAddItem: ItemType=%s, IncomingStacks=%d, MaxStackSize=%d, bStackable=%s"),
		*Manifest.GetItemType().ToString(), RemainingStacks, MaxStackSize, bStackable ? TEXT("true") : TEXT("false"));

	// Step 1: Fill ALL existing stacks of the same type first
	if (bStackable)
	{
		TArray<UInv_InventoryItem*> ExistingItems = InventoryList.FindAllItemsByType(Manifest.GetItemType());
		for (UInv_InventoryItem* ExistingItem : ExistingItems)
		{
			if (RemainingStacks <= 0) break;

			const int32 CurrentStack = ExistingItem->GetTotalStackSize();
			const int32 RoomInStack = MaxStackSize - CurrentStack;
			const int32 AmountToAdd = FMath::Min(RemainingStacks, RoomInStack);

			if (AmountToAdd > 0)
			{
				UE_LOG(LogInvInventoryComp, Log, TEXT("TryAddItem: Adding %d to existing item (current: %d, room: %d)"),
					AmountToAdd, CurrentStack, RoomInStack);

				// Update the item's stack count directly on server
				const int32 NewStackCount = CurrentStack + AmountToAdd;
				ExistingItem->SetTotalStackSize(NewStackCount);

				// Refresh ItemVM for UI updates (on Listen Server / Standalone)
				if (GetOwner()->GetNetMode() == NM_ListenServer || GetOwner()->GetNetMode() == NM_Standalone)
				{
					if (UInv_ItemVM* ItemVM = ExistingItem->GetItemVM())
					{
						ItemVM->RefreshFromSource();
					}
				}

				RemainingStacks -= AmountToAdd;
			}
		}
	}

	// Step 2: Create new items for any remainder (capped at MaxStackSize each)
	// Keep track of the first item we add so we can copy its manifest for additional items
	UInv_InventoryItem* FirstAddedItem = nullptr;

	while (RemainingStacks > 0)
	{
		// Check if we have room for a new item
		const FInv_GridFragment* GridFrag = Manifest.GetFragmentOfType<FInv_GridFragment>();
		const FIntPoint ItemSize = GridFrag ? GridFrag->GetGridSize() : FIntPoint(1, 1);
		const FGameplayTag ItemCategory = UInv_CategoryUtils::GetCategoryFromItemType(Manifest.GetItemType());

		const int32 AvailableSlot = FindFirstAvailableSlot(ItemSize, ItemCategory);
		if (AvailableSlot == INDEX_NONE)
		{
			// No room left - drop the remainder to world
			UE_LOG(LogInvInventoryComp, Log, TEXT("TryAddItem: No room for new item, dropping %d stacks to world"), RemainingStacks);

			// Update the pre-created item's stack count for the dropped item (if it wasn't taken yet)
			if (PreCreatedItem && !FirstAddedItem)
			{
				// First item wasn't added yet, update its manifest
				if (FInv_StackableFragment* MutableStackFrag = PreCreatedItem->GetItemManifestMutable().GetFragmentOfTypeMutable<FInv_StackableFragment>())
				{
					MutableStackFrag->SetStackCount(RemainingStacks);
				}
			}
			// Don't pick up the item - it stays in the world with remaining stacks
			OnNoRoomInInventory.Broadcast();
			return;
		}

		// Create new item with stacks capped at MaxStackSize
		const int32 StacksForNewItem = FMath::Min(RemainingStacks, MaxStackSize);
		UE_LOG(LogInvInventoryComp, Log, TEXT("TryAddItem: Creating new item with %d stacks"), StacksForNewItem);

		UInv_InventoryItem* NewItem = nullptr;

		// First item: use pre-created InventoryItem from ItemComponent
		if (!FirstAddedItem && PreCreatedItem)
		{
			NewItem = InventoryList.AddEntry(ItemComponent);
			FirstAddedItem = NewItem;
		}
		// Additional items: create from manifest copy
		else if (FirstAddedItem)
		{
			// Create a new InventoryItem by copying the first item's manifest
			FInv_ItemManifest ManifestCopy = FirstAddedItem->GetItemManifest();
			NewItem = ManifestCopy.Manifest(GetOwner());
			AddRepSubObj(NewItem);  // Register for replication
			InventoryList.AddEntry(NewItem);
			UE_LOG(LogInvInventoryComp, Log, TEXT("TryAddItem: Created additional item from manifest copy"));
		}
		else
		{
			// Fallback: no pre-created item, use ItemComponent (shouldn't happen normally)
			NewItem = InventoryList.AddEntry(ItemComponent);
			FirstAddedItem = NewItem;
		}

		if (NewItem)
		{
			NewItem->SetTotalStackSize(StacksForNewItem);
			RegisterTickableItem(NewItem);

			// Place item in slot
			NewItem->SetGridIndex(AvailableSlot);
			NewItem->SetGridCategory(ItemCategory);

			UE_LOG(LogInvInventoryComp, Log, TEXT("TryAddItem: Placed %s at slot %d (size: %dx%d)"),
				*ItemCategory.ToString(), AvailableSlot, ItemSize.X, ItemSize.Y);

			// On ListenServer/Standalone, create ItemVM and broadcast
			if (GetOwner()->GetNetMode() == NM_ListenServer || GetOwner()->GetNetMode() == NM_Standalone)
			{
				if (InventoryViewModel)
				{
					UInv_ItemVM* ItemVM = NewItem->GetOrCreateViewModel(InventoryViewModel);
					InventoryViewModel->AddItemVM(ItemVM);
				}
				OnItemAdded.Broadcast(NewItem);
			}
		}

		RemainingStacks -= StacksForNewItem;
	}

	// All stacks were added - pick up the item
	ItemComponent->PickedUp();
}

void UInv_InventoryComponent::Server_AddNewItem_Implementation(UInv_ItemComponent* ItemComponent, int32 StackCount, int32 Remainder)
{
	UInv_InventoryItem* NewItem = InventoryList.AddEntry(ItemComponent);
	NewItem->SetTotalStackSize(StackCount);

	// Register for tick updates if item has tick fragments
	RegisterTickableItem(NewItem);

	// Server determines slot placement BEFORE creating ItemVM
	// Get item size and category from manifest to find appropriate slot
	const FInv_ItemManifest& Manifest = NewItem->GetItemManifest();
	const FInv_GridFragment* GridFrag = Manifest.GetFragmentOfType<FInv_GridFragment>();
	const FIntPoint ItemSize = GridFrag ? GridFrag->GetGridSize() : FIntPoint(1, 1);
	// Get parent category (e.g., Inventory.Item.Consumable) from specific item type (e.g., Inventory.Item.Consumable.Potion.Large)
	const FGameplayTag ItemCategory = UInv_CategoryUtils::GetCategoryFromItemType(Manifest.GetItemType());

	// Find available slot for this category and set it on the InventoryItem (replicated)
	// Each category has its own slot space - a weapon at slot 0 doesn't conflict with a consumable at slot 0
	const int32 AvailableSlot = FindFirstAvailableSlot(ItemSize, ItemCategory);
	if (AvailableSlot != INDEX_NONE)
	{
		NewItem->SetGridIndex(AvailableSlot);
		NewItem->SetGridCategory(ItemCategory);
		UE_LOG(LogInvInventoryComp, Log, TEXT("Server_AddNewItem: Placed %s at slot %d (size: %dx%d)"),
			*ItemCategory.ToString(), AvailableSlot, ItemSize.X, ItemSize.Y);
	}
	else
	{
		UE_LOG(LogInvInventoryComp, Warning, TEXT("Server_AddNewItem: No available slot found for %s (size: %dx%d)"),
			*ItemCategory.ToString(), ItemSize.X, ItemSize.Y);
	}

	// On ListenServer/Standalone, create ItemVM and broadcast
	if (GetOwner()->GetNetMode() == NM_ListenServer || GetOwner()->GetNetMode() == NM_Standalone)
	{
		// Create ItemVM if ViewModel exists
		if (InventoryViewModel)
		{
			UInv_ItemVM* ItemVM = NewItem->GetOrCreateViewModel(InventoryViewModel);
			InventoryViewModel->AddItemVM(ItemVM);
		}

		OnItemAdded.Broadcast(NewItem);
	}

	// Note: PickedUp() is now called by TryAddItem after all items are added
}

void UInv_InventoryComponent::Server_AddStacksToItem_Implementation(UInv_ItemComponent* ItemComponent, int32 StackCount, int32 Remainder)
{
	// Note: This RPC is kept for legacy compatibility but TryAddItem now handles stacking directly
	const FGameplayTag& ItemType = IsValid(ItemComponent) ? ItemComponent->GetItemManifest().GetItemType() : FGameplayTag::EmptyTag;
	UInv_InventoryItem* Item = InventoryList.FindFirstItemByType(ItemType);
	if (!IsValid(Item)) return;

	const int32 NewStackCount = Item->GetTotalStackSize() + StackCount;
	Item->SetTotalStackSize(NewStackCount);
	UE_LOG(LogInvInventoryComp, Log, TEXT("Server_AddStacksToItem: Updated %s stack count to %d"), *ItemType.ToString(), NewStackCount);

	// Refresh the ItemVM so UI updates (on Listen Server / Standalone)
	if (GetOwner()->GetNetMode() == NM_ListenServer || GetOwner()->GetNetMode() == NM_Standalone)
	{
		if (UInv_ItemVM* ItemVM = Item->GetItemVM())
		{
			ItemVM->RefreshFromSource();
			UE_LOG(LogInvInventoryComp, Log, TEXT("Server_AddStacksToItem: Refreshed ItemVM"));
		}
	}

	// Note: PickedUp() is now called by TryAddItem after all items are added
}

// ============================================
// ViewModel Management
// ============================================

UInv_InventoryVM* UInv_InventoryComponent::GetInventoryViewModel()
{
	EnsureViewModelCreated();
	return InventoryViewModel;
}

void UInv_InventoryComponent::EnsureViewModelCreated()
{
	if (!InventoryViewModel)
	{
		// Create ViewModel owned by this component
		InventoryViewModel = NewObject<UInv_InventoryVM>(this);
		InventoryViewModel->InitializeWithComponent(this);

		// Initialize container with grid dimensions
		InventoryViewModel->InitializeContainer(DefaultGridRows, DefaultGridColumns);

		// Process any items that were already replicated before we created the VM
		for (UInv_InventoryItem* Item : GetAllItems())
		{
			// Create ItemVM for existing items (don't broadcast - they were already added)
			UInv_ItemVM* ItemVM = Item->GetOrCreateViewModel(InventoryViewModel);
			InventoryViewModel->AddItemVM(ItemVM);
		}
	}
}

void UInv_InventoryComponent::DestroyViewModel()
{
	if (InventoryViewModel)
	{
		InventoryViewModel->Deinitialize();
		InventoryViewModel = nullptr;
		// ViewModel will be garbage collected
	}
}

void UInv_InventoryComponent::AddDefaultItems()
{
	if (DefaultItems.Num() == 0)
	{
		return;
	}

	UE_LOG(LogInvInventoryComp, Log, TEXT("Adding %d default items to inventory"), DefaultItems.Num());

	for (const FDataTableRowHandle& Handle : DefaultItems)
	{
		// Resolve DataTable row to merged manifest
		FInv_ItemManifest MergedManifest;
		if (!UInv_ItemDataUtils::GetMergedManifestFromHandle(Handle, MergedManifest))
		{
			UE_LOG(LogInvInventoryComp, Warning, TEXT("  Failed to resolve DataTable row: %s"), *Handle.RowName.ToString());
			continue;
		}

		// Get stack info
		const FInv_StackableFragment* StackFrag = MergedManifest.GetFragmentOfType<FInv_StackableFragment>();
		const int32 StackCount = StackFrag ? StackFrag->GetStackSize() : 1;

		// Create the inventory item from merged manifest
		UInv_InventoryItem* NewItem = MergedManifest.Manifest(this);
		if (NewItem)
		{
			NewItem->SetTotalStackSize(StackCount);
			InventoryList.AddEntry(NewItem);

			// Register for tick updates if item has tick fragments
			RegisterTickableItem(NewItem);

			UE_LOG(LogInvInventoryComp, Log, TEXT("  Added default item: %s (stack: %d)"),
				*MergedManifest.GetItemType().ToString(), StackCount);
		}
	}
}

// ============================================
// Slot Management (Server-side placement)
// ============================================

TSet<int32> UInv_InventoryComponent::GetOccupiedSlotsForCategory(const FGameplayTag& CategoryTag) const
{
	TSet<int32> OccupiedSlots;
	const int32 GridColumns = DefaultGridColumns;

	for (UInv_InventoryItem* Item : GetAllItems())
	{
		if (!Item) continue;

		// Only consider items that match the category (using hierarchical matching)
		const FGameplayTag& ItemType = Item->GetItemManifest().GetItemType();
		if (!ItemType.MatchesTag(CategoryTag))
		{
			continue;
		}

		const int32 GridIndex = Item->GetGridIndex();
		if (GridIndex == INDEX_NONE) continue;

		// Get item size from manifest
		const FInv_ItemManifest& Manifest = Item->GetItemManifest();
		const FInv_GridFragment* GridFrag = Manifest.GetFragmentOfType<FInv_GridFragment>();
		const FIntPoint ItemSize = GridFrag ? GridFrag->GetGridSize() : FIntPoint(1, 1);

		// Calculate all slots this item occupies
		const int32 OriginX = GridIndex % GridColumns;
		const int32 OriginY = GridIndex / GridColumns;

		for (int32 dy = 0; dy < ItemSize.Y; ++dy)
		{
			for (int32 dx = 0; dx < ItemSize.X; ++dx)
			{
				const int32 SlotX = OriginX + dx;
				const int32 SlotY = OriginY + dy;
				const int32 SlotIndex = SlotY * GridColumns + SlotX;
				OccupiedSlots.Add(SlotIndex);
			}
		}
	}

	return OccupiedSlots;
}

bool UInv_InventoryComponent::IsSlotOccupiedInCategory(int32 SlotIndex, const FGameplayTag& CategoryTag) const
{
	TSet<int32> OccupiedSlots = GetOccupiedSlotsForCategory(CategoryTag);
	return OccupiedSlots.Contains(SlotIndex);
}

void UInv_InventoryComponent::Server_SplitItem_Implementation(UInv_InventoryItem* SourceItem, int32 SplitAmount)
{
	if (!IsValid(SourceItem))
	{
		UE_LOG(LogInvInventoryComp, Warning, TEXT("Server_SplitItem: Invalid SourceItem"));
		return;
	}

	const int32 CurrentStack = SourceItem->GetTotalStackSize();
	if (SplitAmount <= 0 || SplitAmount >= CurrentStack)
	{
		UE_LOG(LogInvInventoryComp, Warning, TEXT("Server_SplitItem: Invalid SplitAmount %d (current stack: %d)"), SplitAmount, CurrentStack);
		return;
	}

	// Get item manifest for creating the new item
	const FInv_ItemManifest& SourceManifest = SourceItem->GetItemManifest();

	// Find an available slot for the new item
	const FInv_GridFragment* GridFrag = SourceManifest.GetFragmentOfType<FInv_GridFragment>();
	const FIntPoint ItemSize = GridFrag ? GridFrag->GetGridSize() : FIntPoint(1, 1);
	const FGameplayTag ItemCategory = SourceItem->GetGridCategory();

	const int32 AvailableSlot = FindFirstAvailableSlot(ItemSize, ItemCategory);
	if (AvailableSlot == INDEX_NONE)
	{
		UE_LOG(LogInvInventoryComp, Warning, TEXT("Server_SplitItem: No available slot for split item"));
		return;
	}

	// Step 1: Reduce source item's stack count
	const int32 NewSourceStack = CurrentStack - SplitAmount;
	SourceItem->SetTotalStackSize(NewSourceStack);
	UE_LOG(LogInvInventoryComp, Log, TEXT("Server_SplitItem: Reduced source item from %d to %d stacks"), CurrentStack, NewSourceStack);

	// Refresh source ItemVM on Listen Server / Standalone
	if (GetOwner()->GetNetMode() == NM_ListenServer || GetOwner()->GetNetMode() == NM_Standalone)
	{
		if (UInv_ItemVM* SourceVM = SourceItem->GetItemVM())
		{
			SourceVM->RefreshFromSource();
		}
	}

	// Step 2: Create a new InventoryItem with the split amount
	// Copy the manifest from source item
	FInv_ItemManifest NewManifest = SourceManifest;

	// Create the new item from manifest
	UInv_InventoryItem* NewItem = NewManifest.Manifest(this);
	if (!NewItem)
	{
		UE_LOG(LogInvInventoryComp, Error, TEXT("Server_SplitItem: Failed to manifest new item"));
		// Restore source item's stack count
		SourceItem->SetTotalStackSize(CurrentStack);
		return;
	}

	// Set the split amount as the new item's stack count
	NewItem->SetTotalStackSize(SplitAmount);
	NewItem->SetGridIndex(AvailableSlot);
	NewItem->SetGridCategory(ItemCategory);

	// Copy dynamic fragment state from source item (preserves timers, durability, etc.)
	NewItem->CopyDynamicFragmentStateFrom(SourceItem);

	// Step 3: Add to inventory list
	InventoryList.AddEntry(NewItem);

	// Register for tick updates if item has tick fragments
	RegisterTickableItem(NewItem);

	UE_LOG(LogInvInventoryComp, Log, TEXT("Server_SplitItem: Created new item with %d stacks at slot %d"), SplitAmount, AvailableSlot);

	// Step 4: Create ItemVM and broadcast on Listen Server / Standalone
	if (GetOwner()->GetNetMode() == NM_ListenServer || GetOwner()->GetNetMode() == NM_Standalone)
	{
		if (InventoryViewModel)
		{
			UInv_ItemVM* ItemVM = NewItem->GetOrCreateViewModel(InventoryViewModel);
			InventoryViewModel->AddItemVM(ItemVM);
		}

		// Broadcast split event - UI uses this to pick up the new item
		OnItemSplit.Broadcast(NewItem, SourceItem);
	}
}

int32 UInv_InventoryComponent::FindFirstAvailableSlot(const FIntPoint& ItemSize, const FGameplayTag& ItemCategory) const
{
	const int32 GridColumns = DefaultGridColumns;
	const int32 GridRows = DefaultGridRows;
	const int32 TotalSlots = GridColumns * GridRows;

	// Build set of occupied slots for this category only
	TSet<int32> OccupiedSlots = GetOccupiedSlotsForCategory(ItemCategory);

	UE_LOG(LogInvInventoryComp, Log, TEXT("FindFirstAvailableSlot: Category=%s, OccupiedSlots=%d, Size=%dx%d"),
		*ItemCategory.ToString(), OccupiedSlots.Num(), ItemSize.X, ItemSize.Y);

	// Search for first position that can fit the item
	for (int32 SlotIndex = 0; SlotIndex < TotalSlots; ++SlotIndex)
	{
		const int32 OriginX = SlotIndex % GridColumns;
		const int32 OriginY = SlotIndex / GridColumns;

		// Check if item would fit within grid bounds
		if (OriginX + ItemSize.X > GridColumns) continue;
		if (OriginY + ItemSize.Y > GridRows) continue;

		// Check if all required slots are available
		bool bAllSlotsAvailable = true;
		for (int32 dy = 0; dy < ItemSize.Y && bAllSlotsAvailable; ++dy)
		{
			for (int32 dx = 0; dx < ItemSize.X && bAllSlotsAvailable; ++dx)
			{
				const int32 CheckSlot = (OriginY + dy) * GridColumns + (OriginX + dx);
				if (OccupiedSlots.Contains(CheckSlot))
				{
					bAllSlotsAvailable = false;
				}
			}
		}

		if (bAllSlotsAvailable)
		{
			return SlotIndex;
		}
	}

	return INDEX_NONE;
}

// ============================================
// Tick Fragment Management
// ============================================

void UInv_InventoryComponent::RegisterTickableItem(UInv_InventoryItem* Item)
{
	// TODO: Re-implement when dynamic fragments are added back
}

void UInv_InventoryComponent::UnregisterTickableItem(UInv_InventoryItem* Item)
{
	// TODO: Re-implement when dynamic fragments are added back
}

void UInv_InventoryComponent::OnFragmentTick()
{
	// TODO: Re-implement when dynamic fragments are added back
}

void UInv_InventoryComponent::EnsureTickTimerRunning()
{
	if (FragmentTickTimer.IsValid()) return;

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(
			FragmentTickTimer,
			this,
			&UInv_InventoryComponent::OnFragmentTick,
			FragmentTickRate,
			true // bLoop
		);
		UE_LOG(LogInvInventoryComp, Log, TEXT("EnsureTickTimerRunning: Started fragment tick timer (rate: %.2fs)"), FragmentTickRate);
	}
}

void UInv_InventoryComponent::StopTickTimer()
{
	if (!FragmentTickTimer.IsValid()) return;

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(FragmentTickTimer);
		UE_LOG(LogInvInventoryComp, Log, TEXT("StopTickTimer: Stopped fragment tick timer"));
	}
}
