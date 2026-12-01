#include "Widgets/Inventory/Spatial/Inv_InventoryGrid.h"

#include "Inventory.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Overlay.h"
#include "Components/PanelWidget.h"
#include "Components/WrapBox.h"
#include "Framework/Application/SlateApplication.h"
#include "InventoryManagement/Components/Inv_InventoryComponent.h"
#include "InventoryManagement/Utils/Inv_InventoryStatics.h"
#include "Items/Inv_InventoryItem.h"
#include "Items/Components/Inv_ItemComponent.h"
#include "Items/Fragments/Inv_FragmentTags.h"
#include "Items/Fragments/Inv_ItemFragment.h"
#include "Items/Manifest/Inv_ItemManifest.h"
#include "UI/Inv_UIManagerSubsystem.h"
#include "ViewModels/Inv_InventoryVM.h"
#include "ViewModels/Inv_SelectionVM.h"
#include "ViewModels/Inv_ItemVM.h"
#include "ViewModels/Inv_ItemContainerVM.h"
#include "ViewModels/Inv_GridSlotVM.h"
#include "ViewModels/Inv_ItemPopUpVM.h"
#include "Widgets/Inventory/GridSlots/Inv_GridSlot.h"
#include "Widgets/Inventory/Slots/Inv_InteractiveSlot.h"
#include "Widgets/Inventory/HoverItem/Inv_HoverItem.h"
#include "Widgets/Inventory/SlottedItems/Inv_SlottedItem.h"
#include "Widgets/Utils/Inv_WidgetUtils.h"
#include "Widgets/ItemPopUp/Inv_ItemPopUp.h"

// Helper functions for querying inventory state via ContainerVM
namespace InventoryGridHelpers
{
	UInv_InventoryItem* GetItemAt(UInv_ItemContainerVM* Container, int32 SlotIndex)
	{
		if (!Container) return nullptr;
		if (UInv_ItemVM* ItemVM = Container->GetItemAtSlot(SlotIndex))
		{
			return ItemVM->GetInventoryItem();
		}
		return nullptr;
	}

	int32 GetStackCountAt(UInv_ItemContainerVM* Container, int32 SlotIndex)
	{
		if (!Container) return 0;
		if (UInv_ItemVM* ItemVM = Container->GetItemAtSlot(SlotIndex))
		{
			return ItemVM->StackCount;
		}
		return 0;
	}

	int32 GetOriginSlotAt(UInv_ItemContainerVM* Container, int32 SlotIndex)
	{
		if (!Container) return INDEX_NONE;
		return Container->GetOriginSlotForIndex(SlotIndex);
	}

	bool IsSlotAvailable(UInv_ItemContainerVM* Container, int32 SlotIndex)
	{
		if (!Container) return true;
		return !Container->IsSlotOccupied(SlotIndex);
	}
}

void UInv_InventoryGrid::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	ConstructGrid();

	InventoryComponent = UInv_InventoryStatics::GetInventoryComponent(GetOwningPlayer());
	if (InventoryComponent.IsValid())
	{
		InventoryComponent->OnItemAdded.AddDynamic(this, &ThisClass::AddItem);
		InventoryComponent->OnStackChange.AddDynamic(this, &ThisClass::AddStacks);
		InventoryComponent->OnInventoryMenuToggled.AddDynamic(this, &ThisClass::OnInventoryMenuOpened);
		InventoryComponent->OnItemSplit.AddDynamic(this, &ThisClass::OnItemSplitFromServer);

		// Sync any items that were added before the grid was created
		SyncExistingItems();
	}

	// Bind to SelectionVM events for item placement/pickup synchronization
	if (UInv_SelectionVM* Selection = GetSelectionVM())
	{
		Selection->OnPickedUpItemCleared.AddDynamic(this, &ThisClass::OnSelectionPickedUpItemCleared);
		Selection->OnItemPickedUp.AddDynamic(this, &ThisClass::OnSelectionItemPickedUp);
	}
}

void UInv_InventoryGrid::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	const FVector2D CanvasPosition = UInv_WidgetUtils::GetWidgetPosition(Canvas);
	const FVector2D MousePosition = UWidgetLayoutLibrary::GetMousePositionOnViewport(GetOwningPlayer());
	
	if (CursorExitedCanvas(CanvasPosition, UInv_WidgetUtils::GetWidgetSize(Canvas), MousePosition))
	{
		return;
	}
	
	UpdateTileParameters(CanvasPosition, MousePosition);
}

void UInv_InventoryGrid::UpdateTileParameters(const FVector2D& CanvasPos, const FVector2D& MousePos)
{
	if (!bMouseWithinCanvas) return;

	// Calculate the tile quadrant, tile index, and coordinates
	const FIntPoint HoveredTileCoordinates = CalculateHoveredCoordinates(CanvasPos, MousePos);
	
	LastTileParameters = TileParameters;
	TileParameters.TileCoordinates = HoveredTileCoordinates;
	TileParameters.TileIndex = UInv_WidgetUtils::GetIndexFromPosition(HoveredTileCoordinates, Columns);
	TileParameters.TileQuadrant = CalulateTileQuadrant(CanvasPos, MousePos);
	
	OnTileParametersUpdated(TileParameters);
}

void UInv_InventoryGrid::OnTileParametersUpdated(const FInv_TileParameters& Parameters)
{
	UInv_HoverItem* CurrentHover = GetHoverItem();
	if (!IsValid(CurrentHover)) return;

	// Get Hovered Item's Dimensions
	const FIntPoint Dimensions = CurrentHover->GetGridDimensions();
	// Calculate the starting coordinates for highlighting
	const FIntPoint StartingCoordinates = CalculateStartingCoordinate(Parameters.TileCoordinates, Dimensions, Parameters.TileQuadrant);
	ItemDropIndex = UInv_WidgetUtils::GetIndexFromPosition(StartingCoordinates, Columns);

	CurrentQuaryResult = CheckHoverPosition(StartingCoordinates, Dimensions);

	if (CurrentQuaryResult.bHasSpace)
	{
		HighlightSlots(ItemDropIndex, Dimensions);
		return;
	}
	UnHighlightSlots(LastHighlightedIndex, LastHighlightedDimensions);

	if (CurrentQuaryResult.ValidItem.IsValid() && GridSlots.IsValidIndex(CurrentQuaryResult.UpperLeftIndex))
	{
		const FInv_GridFragment* GridFragment = GetFragment<FInv_GridFragment>(CurrentQuaryResult.ValidItem.Get());
		if (GridFragment != nullptr) return;

		ChangeHoverType(CurrentQuaryResult.UpperLeftIndex, GridFragment->GetGridSize(), EInv_GridSlotState::Invalid);
	}
}

FIntPoint UInv_InventoryGrid::CalculateHoveredCoordinates(const FVector2D& CanvasPos, const FVector2D& MousePos) const
{
	return  FIntPoint
	{
		static_cast<int32>(FMath::FloorToInt((MousePos.X - CanvasPos.X) / TileSize)),
		static_cast<int32>(FMath::FloorToInt((MousePos.Y - CanvasPos.Y) / TileSize))
	};
}

EInv_TileQuadrant UInv_InventoryGrid::CalulateTileQuadrant(const FVector2D& CanvasPos, const FVector2D& MousePos) const
{
	// Calculate relative position within current Tile
	const float TileLocalX = FMath::Fmod(MousePos.X - CanvasPos.X, TileSize);
	const float TileLocalY = FMath::Fmod(MousePos.Y - CanvasPos.Y, TileSize);

	// Determine which quadrant Mouse is in
	const bool bIsTop = TileLocalY < TileSize * .5f;
	const bool bIsLeft = TileLocalX < TileSize * .5f;

	EInv_TileQuadrant HoveredTileQuadrant {EInv_TileQuadrant::None};
	if (bIsTop && bIsLeft) HoveredTileQuadrant = EInv_TileQuadrant::TopLeft;
	else if (bIsTop && !bIsLeft) HoveredTileQuadrant = EInv_TileQuadrant::TopRight;
	else if (!bIsTop && bIsLeft) HoveredTileQuadrant = EInv_TileQuadrant::BottomLeft;
	else if (!bIsTop && !bIsLeft) HoveredTileQuadrant = EInv_TileQuadrant::BottomRight;
	
	return HoveredTileQuadrant;
}

FIntPoint UInv_InventoryGrid::CalculateStartingCoordinate(const FIntPoint& Coordinate, const FIntPoint& Dimensions, const EInv_TileQuadrant Quadrant) const
{
	const int32 HasEvenWidth = Dimensions.X % 2 == 0 ? 1 : 0;
	const int32 HasEvenHeight = Dimensions.Y % 2 == 0 ? 1 : 0;

	FIntPoint StartingCoordinate;
	switch (Quadrant)
	{
	case EInv_TileQuadrant::TopLeft:
		StartingCoordinate.X = Coordinate.X - FMath::FloorToInt(0.5f * Dimensions.X);
		StartingCoordinate.Y = Coordinate.Y - FMath::FloorToInt(0.5f * Dimensions.Y);
		break;
	case EInv_TileQuadrant::TopRight:
		StartingCoordinate.X = Coordinate.X - FMath::FloorToInt(0.5f * Dimensions.X) + HasEvenWidth;
		StartingCoordinate.Y = Coordinate.Y - FMath::FloorToInt(0.5f * Dimensions.Y);
		break;
	case EInv_TileQuadrant::BottomLeft:
		StartingCoordinate.X = Coordinate.X - FMath::FloorToInt(0.5f * Dimensions.X);
		StartingCoordinate.Y = Coordinate.Y - FMath::FloorToInt(0.5f * Dimensions.Y) + HasEvenHeight;
		break;
	case EInv_TileQuadrant::BottomRight:
		StartingCoordinate.X = Coordinate.X - FMath::FloorToInt(0.5f * Dimensions.X) + HasEvenHeight;
		StartingCoordinate.Y = Coordinate.Y - FMath::FloorToInt(0.5f * Dimensions.Y) + HasEvenHeight;
		break;
	default:
		UE_LOG(LogInv, Error, TEXT("Invalid Quadrant"));
		return FIntPoint(-1, -1);
		break;
	}
	return StartingCoordinate;
}

FInv_SpaceQuaryResult UInv_InventoryGrid::CheckHoverPosition(const FIntPoint& Position, const FIntPoint& Dimensions)
{
	FInv_SpaceQuaryResult Result;
	if (!IsInGridBounds(UInv_WidgetUtils::GetIndexFromPosition(Position, Columns), Dimensions)) return Result;
	Result.bHasSpace = true;

	// Check if slots are occupied using ContainerVM
	TSet<int32> OccupiedUpperLeftIndices;
	UInv_InventoryStatics::ForEach2D(GridSlots, UInv_WidgetUtils::GetIndexFromPosition(Position, Columns), Dimensions, Columns, [&](const UInv_InteractiveSlot* GridSlot)
	{
		const int32 SlotIndex = GridSlot->GetTileIndex();
		if (ContainerVM && ContainerVM->IsSlotOccupied(SlotIndex))
		{
			int32 OriginIdx = ContainerVM->GetOriginSlotForIndex(SlotIndex);
			OccupiedUpperLeftIndices.Add(OriginIdx);
			Result.bHasSpace = false;
		}
	});

	// if there's only one item in the way, it can potentially be swapped
	if (OccupiedUpperLeftIndices.Num() == 1)
	{
		const int32 OriginIndex = *OccupiedUpperLeftIndices.CreateConstIterator();
		Result.ValidItem = InventoryGridHelpers::GetItemAt(ContainerVM, OriginIndex);
		Result.UpperLeftIndex = OriginIndex;
	}

	return Result;
}

bool UInv_InventoryGrid::CursorExitedCanvas(const FVector2D& BoundaryPos, const FVector2D& BoundarySize, const FVector2D& Location)
{
	bLastMouseWithinCanvas = bMouseWithinCanvas;
	bMouseWithinCanvas = UInv_WidgetUtils::IsWithinBound(BoundaryPos, BoundarySize, Location);
	if (!bMouseWithinCanvas && bLastMouseWithinCanvas)
	{
		UnHighlightSlots(LastHighlightedIndex, LastHighlightedDimensions);
		return true;
	}
	return false;
}

void UInv_InventoryGrid::HighlightSlots(const int32 Index, const FIntPoint& Dimensions)
{
	if (!bMouseWithinCanvas) return;
	UnHighlightSlots(LastHighlightedIndex, LastHighlightedDimensions);
	UInv_InventoryStatics::ForEach2D(GridSlots, Index, Dimensions, Columns, [this](UInv_InteractiveSlot* GridSlot)
	{
		if (UInv_GridSlotVM* SlotVM = GetSlotVM(GridSlot->GetTileIndex()))
		{
			SlotVM->SetSlotState(EInv_GridSlotState::Selected);
		}
	});
	LastHighlightedDimensions = Dimensions;
	LastHighlightedIndex = Index;
}

void UInv_InventoryGrid::UnHighlightSlots(const int32 Index, const FIntPoint& Dimensions)
{
	UInv_InventoryStatics::ForEach2D(GridSlots, Index, Dimensions, Columns, [this](UInv_InteractiveSlot* GridSlot)
	{
		if (UInv_GridSlotVM* SlotVM = GetSlotVM(GridSlot->GetTileIndex()))
		{
			// Check if slot has a displayed item (respects display filter)
			// OccupyingItem is only set for items that pass the display filter
			const bool bHasVisibleItem = SlotVM->HasDisplayedItem();
			SlotVM->SetSlotState(bHasVisibleItem ? EInv_GridSlotState::Occupied : EInv_GridSlotState::Unoccupied);
		}
	});
}

void UInv_InventoryGrid::ChangeHoverType(const int32 Index, const FIntPoint& Dimensions, EInv_GridSlotState GridSlotState)
{
	UnHighlightSlots(LastHighlightedIndex, LastHighlightedDimensions);
	UInv_InventoryStatics::ForEach2D(GridSlots, Index, Dimensions, Columns, [this, SlotState = GridSlotState](UInv_InteractiveSlot* GridSlot)
	{
		if (UInv_GridSlotVM* SlotVM = GetSlotVM(GridSlot->GetTileIndex()))
		{
			SlotVM->SetSlotState(SlotState);
		}
	});

	LastHighlightedIndex = Index;
	LastHighlightedDimensions = Dimensions;
}

void UInv_InventoryGrid::ConstructGrid()
{
	GridSlots.Reserve(Rows * Columns);

	// Use WrapBox for grid slots if available (more efficient than CanvasPanel for uniform grids)
	// Fall back to Canvas if WrapBox is not set up
	UPanelWidget* GridContainer = Contents ? static_cast<UPanelWidget*>(Contents) : static_cast<UPanelWidget*>(Canvas);

	for (int j = 0; j < Rows; j++)
	{
		for (int i = 0; i < Columns; i++)
		{
			UInv_InteractiveSlot* NewSlot = CreateWidget<UInv_InteractiveSlot>(this, GridSlotClass);

			const FIntPoint TilePosition(i, j);
			const int32 SlotIndex = UInv_WidgetUtils::GetIndexFromPosition(TilePosition, Columns);
			NewSlot->SetTileIndex(SlotIndex);
			NewSlot->SetSlotSize(TileSize);

			if (Contents)
			{
				// WrapBox automatically flows children - just add them in order
				Contents->AddChild(NewSlot);
			}
			else
			{
				// Fallback to Canvas with explicit positioning
				Canvas->AddChild(NewSlot);
				UCanvasPanelSlot* CPSlot = UWidgetLayoutLibrary::SlotAsCanvasSlot(NewSlot);
				CPSlot->SetSize(FVector2D(TileSize));
				CPSlot->SetPosition(TilePosition * TileSize);
			}

			GridSlots.Add(NewSlot);

			// Bind event delegates
			NewSlot->OnSlotClicked.AddDynamic(this, &ThisClass::OnSlotClicked);
			NewSlot->OnSlotFocused.AddDynamic(this, &ThisClass::OnSlotFocused);
			NewSlot->OnSlotUnfocused.AddDynamic(this, &ThisClass::OnSlotUnfocused);
			NewSlot->OnContextAction.AddDynamic(this, &ThisClass::OnSlotContextAction);
		}
	}

	// Set up navigation rules between slots
	SetupSlotNavigation();
}

void UInv_InventoryGrid::OnGridSlotClicked(int32 GridIndex, const FPointerEvent& MouseEvent)
{
	UInv_HoverItem* CurrentHover = GetHoverItem();
	if (!IsValid(CurrentHover)) return;
	if (!GridSlots.IsValidIndex(ItemDropIndex)) return;

	if (CurrentQuaryResult.ValidItem.IsValid() && GridSlots.IsValidIndex(CurrentQuaryResult.UpperLeftIndex))
	{
		OnSlottedItemClicked(CurrentQuaryResult.UpperLeftIndex, MouseEvent);
		return;
	}

	if (!IsInGridBounds(ItemDropIndex, CurrentHover->GetGridDimensions())) return;
	// Check if slot is available via ContainerVM
	if (!ContainerVM || !ContainerVM->IsSlotOccupied(ItemDropIndex))
	{
		PutDownOnIndex(ItemDropIndex);
	}
}

void UInv_InventoryGrid::PutDownOnIndex(const int32 Index)
{
	UInv_HoverItem* CurrentHover = GetHoverItem();
	if (!IsValid(CurrentHover)) return;

	UInv_ItemVM* ItemVM = CurrentHover->GetItemViewModel();
	UInv_InventoryItem* Item = CurrentHover->GetInventoryItem();

	if (!ItemVM || !Item || !ContainerVM)
	{
		UE_LOG(LogInv, Warning, TEXT("PutDownOnIndex: Missing ItemVM=%s, Item=%s, or ContainerVM=%s"),
			ItemVM ? TEXT("Valid") : TEXT("null"),
			Item ? TEXT("Valid") : TEXT("null"),
			ContainerVM ? TEXT("Valid") : TEXT("null"));
		return;
	}

	UE_LOG(LogInv, Log, TEXT("PutDownOnIndex: Placing '%s' at index %d (size %dx%d, columns %d)"),
		*ItemVM->GetDisplayName().ToString(), Index, ItemVM->GridSize.X, ItemVM->GridSize.Y, Columns);

	// Place item in VM at the new index (VM is single source of truth)
	bool bPlaced = ContainerVM->AddItem(ItemVM, Index);

	if (bPlaced)
	{
		// Create widget at the VM's slot position (ItemVM has GridSize/GridPadding with defaults)
		UInv_SlottedItem* SlottedItem = CreateSlottedItem(Item, ItemVM->bIsStackable, ItemVM->StackCount, Index);
		AddSlottedItemToCanvas(Index, ItemVM, SlottedItem);
		ItemVMToWidgetMap.Add(ItemVM, SlottedItem);

		// Clear HoverItem first
		ClearHoverItem();

		// Clear SelectionVM's picked up state (widget already in map, so no duplicate)
		if (UInv_SelectionVM* Selection = GetSelectionVM())
		{
			Selection->ClearPickedUpItem();
		}

		RefreshFromContainer();
	}
	else
	{
		UE_LOG(LogInv, Warning, TEXT("PutDownOnIndex: Failed to place item at index %d"), Index);
	}
}

void UInv_InventoryGrid::ClearHoverItem()
{
	// Clear global hover item via centralized utility
	UInv_InventoryStatics::ClearPickedUpItem(this);

	// Also clear local reference if any (legacy cleanup)
	if (IsValid(HoverItem))
	{
		HoverItem->Clear();
		HoverItem->RemoveFromParent();
		HoverItem = nullptr;
	}

	ShowCursor();
}

bool UInv_InventoryGrid::IsSameStackable(const UInv_InventoryItem* ClickedInventoryItem) const
{
	UInv_HoverItem* CurrentHover = GetHoverItem();
	if (!IsValid(CurrentHover)) return false;

	const UInv_InventoryItem* HoveredInventoryItem = CurrentHover->GetInventoryItem();
	if (!IsValid(HoveredInventoryItem)) return false;

	// Check if both items are stackable
	const bool bIsClickedStackable = ClickedInventoryItem->IsStackable();
	const bool bIsHoverStackable = HoveredInventoryItem->IsStackable();
	if (!bIsClickedStackable || !bIsHoverStackable) return false;

	// Check identity (same type, same name, no name overrides)
	// Items with custom name overrides via TextFragment(ItemNameFragment) are unique and cannot stack
	return ClickedInventoryItem->GetItemManifest().HasSameIdentity(HoveredInventoryItem->GetItemManifest());
}

void UInv_InventoryGrid::SwapWithHoveredItem(UInv_InventoryItem* ClickedInventoryItem, const int32 GridIndex)
{
	if (!ContainerVM) return;

	// Get the GlobalHoverItem from InventoryStatics
	UInv_HoverItem* GlobalHover = UInv_InventoryStatics::GetGlobalHoverItem();
	if (!IsValid(GlobalHover)) return;

	UInv_InventoryVM* InvVM = InventoryComponent.IsValid() ? InventoryComponent->GetInventoryViewModel() : nullptr;
	if (!InvVM) return;

	UInv_InventoryItem* HoveredInventoryItem = GlobalHover->GetInventoryItem();
	UInv_ItemVM* HoveredItemVM = GlobalHover->GetItemViewModel();
	UInv_ItemVM* ClickedItemVM = InvVM->FindViewModelForItem(ClickedInventoryItem);

	if (!HoveredItemVM || !ClickedItemVM) return;

	// Save hovered item info before modifying
	const int32 PreviousGridIndex = GlobalHover->GetPreviousGridIndex();

	// Remove clicked item from grid (this also removes from VM)
	RemoveItemFromGrid(ClickedInventoryItem, GridIndex);

	// Place hovered item at the drop location via VM
	bool bPlaced = ContainerVM->AddItem(HoveredItemVM, ItemDropIndex);

	if (bPlaced)
	{
		// Create widget for the hovered item at its new position (ItemVM has GridSize/GridPadding with defaults)
		UInv_SlottedItem* SlottedItem = CreateSlottedItem(HoveredInventoryItem, HoveredItemVM->bIsStackable, HoveredItemVM->StackCount, ItemDropIndex);
		AddSlottedItemToCanvas(ItemDropIndex, HoveredItemVM, SlottedItem);
		ItemVMToWidgetMap.Add(HoveredItemVM, SlottedItem);

		// Clear the current GlobalHoverItem before picking up new item
		UInv_InventoryStatics::ClearPickedUpItem(this);

		// Now pick up the clicked item (the one that was in the slot) using grid's HoverItem config
		PickUpItemWithGridConfig(ClickedItemVM, PreviousGridIndex);

		RefreshFromContainer();
	}
}

bool UInv_InventoryGrid::ShouldSwapStackCounts(const int32 RoomInClickedSlot, const int32 HoveredStackCount, const int32 MaxStackSize) const
{
	return RoomInClickedSlot == 0 && HoveredStackCount < MaxStackSize;
}

void UInv_InventoryGrid::SwapStackCounts(const int32 ClickedStackCount, const int32 HoveredStackCount, const int32 GridIndex)
{
	// Update the clicked item's stack count (authoritative source)
	if (UInv_InventoryItem* ClickedItem = InventoryGridHelpers::GetItemAt(ContainerVM, GridIndex))
	{
		ClickedItem->SetTotalStackSize(HoveredStackCount);
		// Refresh the ViewModel to update UI bindings
		if (UInv_InventoryVM* InvViewModel = InventoryComponent.IsValid() ? InventoryComponent->GetInventoryViewModel() : nullptr)
		{
			if (UInv_ItemVM* ItemVM = InvViewModel->FindViewModelForItem(ClickedItem))
			{
				ItemVM->RefreshFromSource();
			}
		}
	}

	// Update the hovered item's stack count
	UInv_HoverItem* CurrentHover = GetHoverItem();
	if (IsValid(CurrentHover))
	{
		if (UInv_InventoryItem* HoveredItem = CurrentHover->GetInventoryItem())
		{
			HoveredItem->SetTotalStackSize(ClickedStackCount);
			if (UInv_ItemVM* ItemVM = CurrentHover->GetItemViewModel())
			{
				ItemVM->RefreshFromSource();
			}
		}
	}
}

bool UInv_InventoryGrid::ShouldConsumeHoveredItemStacks(const int32 HoveredStackCount, const int32 RoomInClickedSlot) const
{
	return RoomInClickedSlot >= HoveredStackCount;
}

void UInv_InventoryGrid::ConsumeHoveredItemStacks(const int32 ClickedStackCount, const int32 HoveredStackCount, const int32 GridIndex)
{
	const int32 AmountToTransfer = HoveredStackCount;
	const int32 NewClickedStackCount = ClickedStackCount + AmountToTransfer;

	// Update the InventoryItem's stack count (authoritative source)
	if (UInv_InventoryItem* ClickedItem = InventoryGridHelpers::GetItemAt(ContainerVM, GridIndex))
	{
		ClickedItem->SetTotalStackSize(NewClickedStackCount);
		// Refresh the ViewModel to update UI bindings
		if (UInv_InventoryVM* InvViewModel = InventoryComponent.IsValid() ? InventoryComponent->GetInventoryViewModel() : nullptr)
		{
			if (UInv_ItemVM* ItemVM = InvViewModel->FindViewModelForItem(ClickedItem))
			{
				ItemVM->RefreshFromSource();
			}
		}

		ClearHoverItem();
		ShowCursor();

		const FInv_GridFragment* GridFragment = ClickedItem->GetItemManifest().GetFragmentOfType<FInv_GridFragment>();
		const FIntPoint Dimensions = GridFragment ? GridFragment->GetGridSize() : FIntPoint(1, 1);
		HighlightSlots(GridIndex, Dimensions);
	}
}

bool UInv_InventoryGrid::ShouldFillInStack(const int32 RoomInClickedSlot, const int32 HoveredStackCount) const
{
	return RoomInClickedSlot < HoveredStackCount;
}

void UInv_InventoryGrid::FillInStack(const int32 FillAmount, const int32 Remainder, const int32 GridIndex)
{
	const int32 CurrentStackCount = InventoryGridHelpers::GetStackCountAt(ContainerVM, GridIndex);
	const int32 NewStackCount = CurrentStackCount + FillAmount;

	// Update the InventoryItem's stack count (authoritative source)
	if (UInv_InventoryItem* ClickedItem = InventoryGridHelpers::GetItemAt(ContainerVM, GridIndex))
	{
		ClickedItem->SetTotalStackSize(NewStackCount);
		// Refresh the ViewModel to update UI bindings
		if (UInv_InventoryVM* InvViewModel = InventoryComponent.IsValid() ? InventoryComponent->GetInventoryViewModel() : nullptr)
		{
			if (UInv_ItemVM* ItemVM = InvViewModel->FindViewModelForItem(ClickedItem))
			{
				ItemVM->RefreshFromSource();
			}
		}
	}

	// Update the hovered item's stack count
	UInv_HoverItem* CurrentHover = GetHoverItem();
	if (IsValid(CurrentHover))
	{
		if (UInv_InventoryItem* HoveredItem = CurrentHover->GetInventoryItem())
		{
			HoveredItem->SetTotalStackSize(Remainder);
			if (UInv_ItemVM* ItemVM = CurrentHover->GetItemViewModel())
			{
				ItemVM->RefreshFromSource();
			}
		}
	}
}

UUserWidget* UInv_InventoryGrid::GetVisibleCursorWidget()
{
	if (!IsValid(GetOwningPlayer())) return nullptr;
	if (!IsValid(VisibleCursorWidget))
	{
		VisibleCursorWidget = CreateWidget<UUserWidget>(GetOwningPlayer(), VisibleCursorWidgetClass);
	}
	return VisibleCursorWidget;
}

UUserWidget* UInv_InventoryGrid::GetHiddenCursorWidget()
{
	if (!IsValid(GetOwningPlayer())) return nullptr;
	if (!IsValid(HiddenCursorWidget))
	{
		HiddenCursorWidget = CreateWidget<UUserWidget>(GetOwningPlayer(), HiddenCursorWidgetClass);
	}
	return HiddenCursorWidget;
}

void UInv_InventoryGrid::ShowCursor()
{
	if (!IsValid(GetOwningPlayer())) return;
	GetOwningPlayer()->SetMouseCursorWidget(EMouseCursor::Default, GetVisibleCursorWidget());
}

void UInv_InventoryGrid::HideCursor()
{
	if (!IsValid(GetOwningPlayer())) return;
	GetOwningPlayer()->SetMouseCursorWidget(EMouseCursor::Default, GetHiddenCursorWidget());
}

void UInv_InventoryGrid::SetOwningCanvas(UCanvasPanel* OwningCanvas)
{
	OwningCanvasPanel = OwningCanvas;
}

void UInv_InventoryGrid::OnGridSlotHovered(int32 GridIndex, const FPointerEvent& MouseEvent)
{
	if (HasHoverItem()) return;

	// Highlight slot via ViewModel if available
	if (InventoryGridHelpers::IsSlotAvailable(ContainerVM, GridIndex))
	{
		if (UInv_GridSlotVM* SlotVM = GetSlotVM(GridIndex))
		{
			// For unoccupied slots, show Selected state on hover (potential drop target)
			SlotVM->SetSlotState(EInv_GridSlotState::Selected);
		}
	}

	// Update SelectionVM with hovered slot
	if (UInv_SelectionVM* Selection = GetSelectionVM())
	{
		if (ContainerVM && ContainerVM->Slots.IsValidIndex(GridIndex))
		{
			Selection->SetHoveredSlot(ContainerVM->Slots[GridIndex]);
		}
	}
}

void UInv_InventoryGrid::OnGridSlotUnHovered(int32 GridIndex, const FPointerEvent& MouseEvent)
{
	if (HasHoverItem()) return;

	// Restore slot state via ViewModel
	if (UInv_GridSlotVM* SlotVM = GetSlotVM(GridIndex))
	{
		// Check if slot has a displayed item (respects display filter)
		// OccupyingItem is only set for items that pass the display filter
		const bool bHasVisibleItem = SlotVM->HasDisplayedItem();
		SlotVM->SetSlotState(bHasVisibleItem ? EInv_GridSlotState::Occupied : EInv_GridSlotState::Unoccupied);
	}

	// Clear hovered slot in SelectionVM
	if (UInv_SelectionVM* Selection = GetSelectionVM())
	{
		Selection->SetHoveredSlot(nullptr);
	}
}

bool UInv_InventoryGrid::MatchesCategory(const UInv_InventoryItem* Item) const
{
	// Null check
	if (!IsValid(Item))
	{
		return false;
	}

	// If no category tag filter is set, show all items
	if (!CategoryTag.IsValid())
	{
		return true;
	}

	// Use tag-based filtering
	const FGameplayTag& ItemTag = Item->GetItemManifest().GetItemType();

	// Check if tag is valid - invalid tags will cause MatchesTag to error
	// This can happen if Blueprint assets have old/incorrect tag strings
	if (!ItemTag.IsValid())
	{
		UE_LOG(LogInv, Warning, TEXT("MatchesCategory: Item %s has invalid ItemType tag - skipping filter"),
			*Item->GetName());
		// Show items with invalid tags (don't hide them, let user see them)
		return true;
	}

	// Hierarchical matching: Inventory.Item.Weapon matches Inventory.Item.Weapon.Axe
	return ItemTag.MatchesTag(CategoryTag);
}

FInv_SlotAvailabilityResult UInv_InventoryGrid::HasRoomForItem(const UInv_ItemComponent* ItemComponent)
{
	return HasRoomForItem(ItemComponent->GetItemManifest());
}

FInv_SlotAvailabilityResult UInv_InventoryGrid::HasRoomForItem(const UInv_InventoryItem* Item, const int32 StackAmountOverride)
{
	return HasRoomForItem(Item->GetItemManifest(), StackAmountOverride);
}

FInv_SlotAvailabilityResult UInv_InventoryGrid::HasRoomForItem(const FInv_ItemManifest& Manifest, const int32 StackAmountOverride)
{
	FInv_SlotAvailabilityResult Result;

	const FInv_StackableFragment* StackableFragment = Manifest.GetFragmentOfType<FInv_StackableFragment>();
	Result.bStackable = StackableFragment != nullptr;

	const int32 MaxStackSize = Result.bStackable ? StackableFragment->GetMaxStackSize() : 1;
	int32 AmountToFill = StackableFragment ? StackableFragment->GetStackSize() : 1;
	if (StackAmountOverride != -1 && Result.bStackable)
	{
		AmountToFill = StackAmountOverride;
	}

	TSet<int32> CheckedIndices;
	for (const auto& GridSlot : GridSlots)
	{
		if (AmountToFill == 0) break;
		const int32 SlotIndex = GridSlot->GetTileIndex();
		if (IsIndexClaimed(CheckedIndices, SlotIndex)) continue;

		if (!IsInGridBounds(SlotIndex, GetItemDimensions(Manifest))) continue;

		TSet<int32> TentativelyClaimed;
		if (!HasRoomAtIndex(GridSlot, GetItemDimensions(Manifest), CheckedIndices, TentativelyClaimed, Manifest.GetItemType(), MaxStackSize))
		{
			continue;
		}

		const int32 AmountToFillInSlot = DetermineFillAmountForSlot(Result.bStackable, MaxStackSize, AmountToFill, GridSlot);
		if (AmountToFillInSlot == 0) continue;

		CheckedIndices.Append(TentativelyClaimed);

		const bool bHasItem = ContainerVM && ContainerVM->IsSlotOccupied(SlotIndex);
		const int32 OriginIndex = bHasItem ? InventoryGridHelpers::GetOriginSlotAt(ContainerVM, SlotIndex) : SlotIndex;

		Result.TotalRoomToFill += AmountToFillInSlot;
		Result.SlotAvailabilities.Emplace(FInv_SlotAvailability
			{
				OriginIndex,
				Result.bStackable ? AmountToFillInSlot : 0,
				bHasItem
			});

		AmountToFill -= AmountToFillInSlot;
		Result.Remainder = AmountToFill;

		if (AmountToFill == 0) return Result;
	}
	return Result;
}

void UInv_InventoryGrid::AddItem(UInv_InventoryItem* Item)
{
	// VM already handles placement - we just need to create the widget
	// Category filtering is handled by RefreshFromContainer() using visibility toggling
	if (!IsValid(Item))
	{
		return;
	}

	// Get the ItemVM - it knows where the item is placed
	UInv_InventoryVM* InvVM = InventoryComponent.IsValid() ? InventoryComponent->GetInventoryViewModel() : nullptr;
	UInv_ItemVM* ItemVM = InvVM ? InvVM->FindViewModelForItem(Item) : nullptr;

	if (!ItemVM)
	{
		UE_LOG(LogInv, Warning, TEXT("AddItem: No ItemVM found for %s - item may not have been added to VM yet"), *Item->GetName());
		return;
	}

	// Check if widget already exists for this ItemVM
	if (ItemVMToWidgetMap.Contains(ItemVM))
	{
		UE_LOG(LogInv, Log, TEXT("AddItem: Widget already exists for %s"), *Item->GetName());
		RefreshFromContainer();
		return;
	}

	// Get slot index from the VM (single source of truth)
	const int32 SlotIndex = ItemVM->SlotIndex;
	if (SlotIndex == INDEX_NONE)
	{
		UE_LOG(LogInv, Warning, TEXT("AddItem: ItemVM has no SlotIndex for %s - placement may have failed"), *Item->GetName());
		return;
	}
	UE_LOG(LogInv, Log, TEXT("AddItem: Creating widget for %s at VM slot %d"), *Item->GetName(), SlotIndex);

	// Create widget at the VM's slot position
	// ItemVM already has GridSize/GridPadding with defaults (1x1, 0) if no GridFragment exists
	const bool bStackable = ItemVM->bIsStackable;
	const int32 StackAmount = ItemVM->StackCount;

	UInv_SlottedItem* SlottedItem = CreateSlottedItem(Item, bStackable, StackAmount, SlotIndex);
	AddSlottedItemToCanvas(SlotIndex, ItemVM, SlottedItem);

	// Add to ItemVM-keyed map
	ItemVMToWidgetMap.Add(ItemVM, SlottedItem);

	// Update grid slots to reflect the placement (for visual slot state)
	UpdateGridSlots(Item, SlotIndex, bStackable, StackAmount);

	// Refresh visibility based on current category filter
	RefreshFromContainer();

	// Auto-select the newly added item so the description panel shows immediately
	if (UInv_SelectionVM* Selection = GetSelectionVM())
	{
		Selection->SetSelectedItem(ItemVM);
	}
}

void UInv_InventoryGrid::SyncExistingItems()
{
	if (!InventoryComponent.IsValid())
	{
		UE_LOG(LogInv, Warning, TEXT("SyncExistingItems: No InventoryComponent"));
		return;
	}

	// Get all items from the inventory component
	// Items are already placed in VM - we just need to create widgets for them
	TArray<UInv_InventoryItem*> AllItems = InventoryComponent->GetAllItems();
	UE_LOG(LogInv, Log, TEXT("SyncExistingItems: Found %d items in inventory, syncing ALL to grid"), AllItems.Num());

	for (UInv_InventoryItem* Item : AllItems)
	{
		if (IsValid(Item))
		{
			// Check if widget already exists for this item
			if (FindSlottedItemForInventoryItem(Item) == nullptr)
			{
				// AddItem will use VM's placement (single source of truth)
				// It also handles RefreshFromContainer internally, but we'll call it once at the end
				AddItem(Item);
			}
		}
	}

	// Final refresh to ensure visibility is correct for current category filter
	RefreshFromContainer();
}

void UInv_InventoryGrid::AddItemToIndices(const FInv_SlotAvailabilityResult& Result, UInv_InventoryItem* NewItem)
{
	for (const auto& Availability : Result.SlotAvailabilities)
	{
		AddItemAtIndex(NewItem, Availability.Index, Result.bStackable, Availability.AmountToFill);
		UpdateGridSlots(NewItem, Availability.Index, Result.bStackable, Availability.AmountToFill);
	}
}

void UInv_InventoryGrid::AddItemAtIndex(UInv_InventoryItem* Item, const int32 Index, const bool bStackable, const int32 StackAmount)
{
	// ImageFragment is required for display
	const FInv_ImageFragment* ImageFragment = Item->GetItemManifest().GetFragmentOfType<FInv_ImageFragment>();
	if (!ImageFragment) return;

	UInv_SlottedItem* SlottedItem = CreateSlottedItem(Item, bStackable, StackAmount, Index);

	// Get ItemVM for positioning (uses default 1x1 size if no GridFragment)
	UInv_ItemVM* ItemVM = SlottedItem->GetItemViewModel();
	AddSlottedItemToCanvas(Index, ItemVM, SlottedItem);

	// Add to ItemVM-keyed map (ItemVM is the source of truth)
	if (ItemVM)
	{
		ItemVMToWidgetMap.Add(ItemVM, SlottedItem);
	}
	else
	{
		UE_LOG(LogInv, Warning, TEXT("AddItemAtIndex: SlottedItem has no ItemVM - cannot add to widget map"));
	}
}

UInv_SlottedItem* UInv_InventoryGrid::CreateSlottedItem(UInv_InventoryItem* Item, const bool bStackable, const int32 StackAmount, const int32 Index)
{
	UInv_SlottedItem* SlottedItem = CreateWidget<UInv_SlottedItem>(GetOwningPlayer(), SlottedItemClass);
	SlottedItem->SetGridIndex(Index);

	// Get ItemViewModel from InventoryViewModel
	if (UInv_InventoryVM* InvViewModel = InventoryComponent.IsValid() ? InventoryComponent->GetInventoryViewModel() : nullptr)
	{
		UInv_ItemVM* ItemVM = InvViewModel->FindViewModelForItem(Item);
		if (ItemVM)
		{
			SlottedItem->SetItemViewModel(ItemVM);
			UE_LOG(LogTemp, Log, TEXT("CreateSlottedItem: Set ItemViewModel for item at index %d"), Index);
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("CreateSlottedItem: No ItemViewModel found for item at index %d - ViewModel may not have been created yet"), Index);
		}
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("CreateSlottedItem: No InventoryViewModel available"));
	}

	// Bind click action - SlottedItem blocks input to underlying slot
	// This routes clicks to the grid's proper pickup/swap logic
	SlottedItem->OnSlottedItemClicked.AddDynamic(this, &ThisClass::HandleSlottedItemClicked);

	// Bind context action (right-click) - SlottedItem blocks input to underlying slot
	SlottedItem->OnContextAction.AddDynamic(this, &ThisClass::HandleSlottedItemContextAction);

	return SlottedItem;
}

void UInv_InventoryGrid::AddSlottedItemToCanvas(const int32 Index, const FInv_GridFragment* GridFragment, UInv_SlottedItem* SlottedItem) const
{
	Canvas->AddChild(SlottedItem);
	UCanvasPanelSlot* CanvasSlot = UWidgetLayoutLibrary::SlotAsCanvasSlot(SlottedItem);
	CanvasSlot->SetSize(GetDrawSize(GridFragment));
	const FVector2D DrawPosition = UInv_WidgetUtils::GetPositionFromIndex(Index, Columns) * TileSize;
	const FVector2D DrawPosWithPadding = DrawPosition + FVector2D(GridFragment->GetGridPadding());
	CanvasSlot->SetPosition(DrawPosWithPadding);
}

void UInv_InventoryGrid::AddSlottedItemToCanvas(const int32 Index, const UInv_ItemVM* ItemVM, UInv_SlottedItem* SlottedItem) const
{
	Canvas->AddChild(SlottedItem);
	UCanvasPanelSlot* CanvasSlot = UWidgetLayoutLibrary::SlotAsCanvasSlot(SlottedItem);
	CanvasSlot->SetSize(GetDrawSize(ItemVM));
	const FVector2D DrawPosition = UInv_WidgetUtils::GetPositionFromIndex(Index, Columns) * TileSize;
	const float ItemPadding = ItemVM ? ItemVM->GridPadding : 0.0f;
	const FVector2D DrawPosWithPadding = DrawPosition + FVector2D(ItemPadding);
	CanvasSlot->SetPosition(DrawPosWithPadding);
}

void UInv_InventoryGrid::UpdateGridSlots(UInv_InventoryItem* NewItem, const int32 Index, bool bStackableItem, const int32 StackAmount)
{
	check(GridSlots.IsValidIndex(Index));

	// In MVVM, slot states are managed by ContainerVM via RecomputeOccupancy()
	// We just need to update the visual state of GridSlotVMs
	const FInv_GridFragment* GridFragment = NewItem->GetItemManifest().GetFragmentOfType<FInv_GridFragment>();
	const FIntPoint Dimensions = GridFragment ? GridFragment->GetGridSize() : FIntPoint(1, 1);

	UInv_InventoryStatics::ForEach2D(GridSlots, Index, Dimensions, Columns, [this](UInv_InteractiveSlot* GridSlot)
	{
		if (UInv_GridSlotVM* SlotVM = GetSlotVM(GridSlot->GetTileIndex()))
		{
			SlotVM->SetSlotState(EInv_GridSlotState::Occupied);
		}
	});
}

bool UInv_InventoryGrid::IsIndexClaimed(const TSet<int32>& CheckedIndices, const int32 Index) const
{
	return CheckedIndices.Contains(Index);
}

bool UInv_InventoryGrid::HasRoomAtIndex(const UInv_InteractiveSlot* GridSlot, const FIntPoint& Dimensions,
	TSet<int32>& CheckedIndices, TSet<int32>& OutTentativelyClaimed, const FGameplayTag& ItemType,const int32 MaxStackSize)
{
	bool bHasRoomAtIndex = true;
	UInv_InventoryStatics::ForEach2D(GridSlots, GridSlot->GetTileIndex(), Dimensions, Columns, [&](const UInv_InteractiveSlot* SubGridSlot)
	{
		if (CheckSlotConstraints(GridSlot, SubGridSlot, CheckedIndices, OutTentativelyClaimed, ItemType, MaxStackSize))
		{
			OutTentativelyClaimed.Add(SubGridSlot->GetTileIndex());
		}
		else
		{
			CheckedIndices.Add(SubGridSlot->GetTileIndex());
			bHasRoomAtIndex = false;
		}
	});

	return bHasRoomAtIndex;
}

bool UInv_InventoryGrid::CheckSlotConstraints(const UInv_InteractiveSlot* GridSlot, const UInv_InteractiveSlot* SubGridSlot, const TSet<int32>& CheckedIndices, TSet<int32>& OutTentativelyClaimed, const FGameplayTag& ItemType, const int32 MaxStackSize) const
{
	const int32 SubSlotIndex = SubGridSlot->GetTileIndex();
	if (IsIndexClaimed(CheckedIndices, SubSlotIndex)) return false;
	if (!HasValidItem(SubGridSlot))
	{
		OutTentativelyClaimed.Add(SubSlotIndex);
		return true;
	}
	if (!IsUpperLeftSlot(GridSlot, SubGridSlot)) return false;

	const UInv_InventoryItem* SubItem = InventoryGridHelpers::GetItemAt(ContainerVM, SubSlotIndex);
	if (!SubItem || !SubItem->IsStackable()) return false;

	if (!DoesItemTypeMatch(SubItem, ItemType)) return false;

	const int32 SlotIndex = GridSlot->GetTileIndex();
	if (InventoryGridHelpers::GetStackCountAt(ContainerVM, SlotIndex) >= MaxStackSize) return false;

	return true;
}

FIntPoint UInv_InventoryGrid::GetItemDimensions(const FInv_ItemManifest& Manifest) const
{
	const FInv_GridFragment* GridFragment = Manifest.GetFragmentOfType<FInv_GridFragment>();
	return GridFragment ? GridFragment->GetGridSize() : FIntPoint(1, 1);
}

bool UInv_InventoryGrid::HasValidItem(const UInv_InteractiveSlot* GridSlot) const
{
	const int32 SlotIndex = GridSlot->GetTileIndex();
	return ContainerVM && ContainerVM->IsSlotOccupied(SlotIndex);
}

bool UInv_InventoryGrid::IsUpperLeftSlot(const UInv_InteractiveSlot* GridSlot, const UInv_InteractiveSlot* SubGridSlot) const
{
	const int32 SubOrigin = InventoryGridHelpers::GetOriginSlotAt(ContainerVM, SubGridSlot->GetTileIndex());
	return SubOrigin == GridSlot->GetTileIndex();
}

bool UInv_InventoryGrid::DoesItemTypeMatch(const UInv_InventoryItem* SubItem, const FGameplayTag& ItemType) const
{
	return SubItem->GetItemManifest().GetItemType().MatchesTagExact(ItemType);
}

bool UInv_InventoryGrid::IsInGridBounds(const int32 StartIndex, const FIntPoint& ItemDimensions) const
{
	if (StartIndex < 0 || StartIndex >= GridSlots.Num()) return false;
	const int32 EndColumn = (StartIndex % Columns) + ItemDimensions.X;
	const int32 EndRow = (StartIndex / Columns) + ItemDimensions.Y;
	return EndColumn <= Columns && EndRow <= Rows;
}

int32 UInv_InventoryGrid::DetermineFillAmountForSlot(const bool bStackable, const int32 MaxStackSize, const int32 AmountToFill, const UInv_InteractiveSlot* GridSlot) const
{
	const int32 RoomInSlot = MaxStackSize - GetStackAmount(GridSlot);
	return bStackable ? FMath::Min(AmountToFill, RoomInSlot) : 1;
}

int32 UInv_InventoryGrid::GetStackAmount(const UInv_InteractiveSlot* GridSlot) const
{
	const int32 SlotIndex = GridSlot->GetTileIndex();
	const int32 OriginIndex = InventoryGridHelpers::GetOriginSlotAt(ContainerVM, SlotIndex);
	// If there's an origin, get stack count from there; otherwise use the slot itself
	return InventoryGridHelpers::GetStackCountAt(ContainerVM, OriginIndex != INDEX_NONE ? OriginIndex : SlotIndex);
}

void UInv_InventoryGrid::AddStacks(const FInv_SlotAvailabilityResult& Result)
{
	// NOTE: Stack count updates are now handled by Server_AddStacksToItem which refreshes ItemVM directly
	// This function is kept for backward compatibility but the main stacking flow no longer uses it
	// The server is authoritative for stack count changes

	if (!IsValid(Result.Item))
	{
		return;
	}

	// For slots without existing items, we may still need to handle widget creation
	// However, this case is now handled by Server_AddNewItem -> OnItemAdded -> AddItem
	// So this function is effectively deprecated for the main stacking flow
	UE_LOG(LogInv, Log, TEXT("AddStacks: Called with %d SlotAvailabilities (server handles stack updates now)"),
		Result.SlotAvailabilities.Num());
}

void UInv_InventoryGrid::OnSlottedItemClicked(int32 GridIndex, const FPointerEvent& MouseEvent)
{
	UInv_InventoryStatics::ItemUnHovered(GetOwningPlayer());

	check(GridSlots.IsValidIndex(GridIndex));
	UInv_InventoryItem* ClickedInventoryItem = InventoryGridHelpers::GetItemAt(ContainerVM, GridIndex);

	UInv_HoverItem* CurrentHover = GetHoverItem();
	if (!IsValid(CurrentHover))
	{
		PickupHoverItem(ClickedInventoryItem, GridIndex);
		return;
	}

	// does the hovered item and clicked item share type and stackable?
	if (IsSameStackable(ClickedInventoryItem))
	{
		const int32 ClickedStackCount = InventoryGridHelpers::GetStackCountAt(ContainerVM, GridIndex);
		const FInv_StackableFragment* StackableFragment = ClickedInventoryItem->GetItemManifest().GetFragmentOfType<FInv_StackableFragment>();
		const int32 MaxStackSize = StackableFragment->GetMaxStackSize();
		const int32 RoomInClickedSlot = MaxStackSize - ClickedStackCount;
		const int32 HoveredStackCount = CurrentHover->GetStackCount();

		// Should we swap the stack counts? RoomInClickedSlot == 0 && HoveredStackCount < MaxStackSize
		if (ShouldSwapStackCounts(RoomInClickedSlot, HoveredStackCount, MaxStackSize))
		{
			SwapStackCounts(ClickedStackCount, HoveredStackCount, GridIndex);
			return;
		}

		// Should we consume the hover item's stacks? RoomInClickedSlot >= HoveredStackCount
		if (ShouldConsumeHoveredItemStacks(HoveredStackCount, RoomInClickedSlot))
		{
			ConsumeHoveredItemStacks(ClickedStackCount, HoveredStackCount, GridIndex);
			return;
		}

		// Should we fill in the stacks of clicked Item and consume hover item? RoomInClickedSlot < HoveredStackCount
		if (ShouldFillInStack(RoomInClickedSlot, HoveredStackCount))
		{
			FillInStack(RoomInClickedSlot, HoveredStackCount - RoomInClickedSlot, GridIndex);
			return;
		}

		// Clicked Slot is already full - Do nothing
		if (RoomInClickedSlot == 0) return;
	}

	// make sure we can swap with a valid item
	if (CurrentQuaryResult.ValidItem.IsValid())
	{
		SwapWithHoveredItem(ClickedInventoryItem, GridIndex);
	}
}

void UInv_InventoryGrid::OnSlottedItemContextAction(int32 GridIndex)
{
	// Right-click or gamepad context action - show popup menu
	if (!GridSlots.IsValidIndex(GridIndex)) return;

	UInv_InventoryItem* ContextItem = InventoryGridHelpers::GetItemAt(ContainerVM, GridIndex);
	if (!IsValid(ContextItem)) return;

	CreateItemPopUp(GridIndex);
}

void UInv_InventoryGrid::HandleSlottedItemContextAction(UInv_SlottedItem* SlottedItem, UInv_ItemVM* ItemVM)
{
	if (!SlottedItem || !ItemVM)
	{
		UE_LOG(LogInv, Warning, TEXT("HandleSlottedItemContextAction: Invalid SlottedItem or ItemVM"));
		return;
	}

	// Get the grid index from the slotted item
	const int32 GridIndex = SlottedItem->GetGridIndex();

	UE_LOG(LogInv, Log, TEXT("HandleSlottedItemContextAction: SlottedItem=%s, ItemVM=%s, GridIndex=%d"),
		*SlottedItem->GetName(),
		*ItemVM->GetDisplayName().ToString(),
		GridIndex);

	// Forward to the existing context action handler
	OnSlottedItemContextAction(GridIndex);
}

void UInv_InventoryGrid::HandleSlottedItemClicked(UInv_SlottedItem* SlottedItem)
{
	if (!SlottedItem)
	{
		UE_LOG(LogInv, Warning, TEXT("HandleSlottedItemClicked: Invalid SlottedItem"));
		return;
	}

	const int32 GridIndex = SlottedItem->GetGridIndex();
	UInv_InventoryItem* ClickedItem = SlottedItem->GetInventoryItem();

	UE_LOG(LogInv, Log, TEXT("HandleSlottedItemClicked: SlottedItem=%s, GridIndex=%d, Item=%s"),
		*SlottedItem->GetName(),
		GridIndex,
		ClickedItem ? *ClickedItem->GetName() : TEXT("nullptr"));

	// Check if we're holding an item already
	if (HasHoverItem())
	{
		// We have a hover item - trigger swap/stack logic via OnSlottedItemClicked
		FPointerEvent DummyEvent;
		OnSlottedItemClicked(GridIndex, DummyEvent);
	}
	else if (ClickedItem)
	{
		// Not holding anything - pick up this item properly
		// This creates the HoverItem widget AND updates SelectionVM
		PickupHoverItem(ClickedItem, GridIndex);
	}
}

void UInv_InventoryGrid::CreateItemPopUp(const int32 GridIndex)
{
	UInv_InventoryItem* RightClickedItem = InventoryGridHelpers::GetItemAt(ContainerVM, GridIndex);

	UE_LOG(LogInv, Log, TEXT("CreateItemPopUp: GridIndex=%d, RightClickedItem=%s, ItemPopUp=%s, ItemPopupClass=%s, OwningCanvasPanel=%s"),
		GridIndex,
		RightClickedItem ? *RightClickedItem->GetName() : TEXT("nullptr"),
		IsValid(ItemPopUp) ? TEXT("exists") : TEXT("null"),
		ItemPopupClass ? TEXT("set") : TEXT("NOT SET"),
		OwningCanvasPanel.IsValid() ? TEXT("valid") : TEXT("INVALID"));

	if (!IsValid(RightClickedItem))
	{
		UE_LOG(LogInv, Warning, TEXT("CreateItemPopUp: No item at GridIndex %d - ContainerVM=%p, IsSlotOccupied=%s"),
			GridIndex,
			ContainerVM.Get(),
			ContainerVM ? (ContainerVM->IsSlotOccupied(GridIndex) ? TEXT("true") : TEXT("false")) : TEXT("N/A"));
		return;
	}

	// Check if popup already exists
	if (IsValid(ItemPopUp))
	{
		UE_LOG(LogInv, Log, TEXT("CreateItemPopUp: Popup already exists, skipping creation"));
		return;
	}

	if (!ItemPopupClass)
	{
		UE_LOG(LogInv, Warning, TEXT("CreateItemPopUp: ItemPopupClass is not set!"));
		return;
	}

	if (!OwningCanvasPanel.IsValid())
	{
		UE_LOG(LogInv, Warning, TEXT("CreateItemPopUp: OwningCanvasPanel is not set!"));
		return;
	}

	// Note: Context action state is now managed locally by the grid widget

	// Create popup and add to canvas (like original project)
	ItemPopUp = CreateWidget<UInv_ItemPopUp>(this, ItemPopupClass);
	ItemPopUp->SetGridIndex(GridIndex);

	// Bind to OnClosed to clear our reference when popup closes
	ItemPopUp->OnClosed.AddDynamic(this, &ThisClass::OnItemPopUpClosed);

	// Add to canvas and position
	OwningCanvasPanel->AddChild(ItemPopUp);
	UCanvasPanelSlot* CanvasSlot = UWidgetLayoutLibrary::SlotAsCanvasSlot(ItemPopUp);
	const FVector2D MousePosition = UWidgetLayoutLibrary::GetMousePositionOnViewport(GetOwningPlayer());
	CanvasSlot->SetPosition(MousePosition - ItemPopUpOffset);
	CanvasSlot->SetSize(ItemPopUp->GetBoxSize());

	// Activate the widget for CommonUI focus behavior
	ItemPopUp->ActivateWidget();

	// Store the popup index for later use
	PopupSlotIndex = GridIndex;

	const int32 StackCount = InventoryGridHelpers::GetStackCountAt(ContainerVM, GridIndex);
	const int32 SliderMax = StackCount - 1;
	if (RightClickedItem->IsStackable() && SliderMax > 0)
	{
		ItemPopUp->OnSplit.BindDynamic(this, &ThisClass::OnPopUpMenuSplit);
		ItemPopUp->SetSliderParams(SliderMax, FMath::Max(1, StackCount / 2));
	}
	else
	{
		ItemPopUp->CollapseSplitButton();
	}

	ItemPopUp->OnDrop.BindDynamic(this, &ThisClass::OnPopUpMenuDrop);

	// Check for consumable OR equipment - both use the "Use/Equip" button
	const bool bIsConsumable = RightClickedItem->IsConsumable();
	const bool bIsEquipment = RightClickedItem->GetItemManifest().GetFragmentOfType<FInv_EquipmentFragment>() != nullptr;

	if (bIsConsumable || bIsEquipment)
	{
		ItemPopUp->OnConsume.BindDynamic(this, &ThisClass::OnPopUpMenuUse);
	}
	else
	{
		ItemPopUp->CollapseConsumeButton();
	}
}

void UInv_InventoryGrid::PutHoverItemBack()
{
	if (!HasHoverItem()) return;

	// Clear the picked up state - the widget handles returning item to container
	if (UInv_SelectionVM* Selection = GetSelectionVM())
	{
		Selection->ClearPickedUpItem();
	}

	// Clear the hover item widget
	ClearHoverItem();
}

void UInv_InventoryGrid::OnPopUpMenuSplit(int32 SplitAmount, int32 Index)
{
	UInv_InventoryItem* RightClickedItem = InventoryGridHelpers::GetItemAt(ContainerVM, Index);
	if (!IsValid(RightClickedItem)) return;
	if (!RightClickedItem->IsStackable()) return;
	if (!InventoryComponent.IsValid()) return;

	// Call server RPC to create a new item with the split amount
	// OnItemSplitFromServer will handle picking up the new item
	InventoryComponent->Server_SplitItem(RightClickedItem, SplitAmount);
}

void UInv_InventoryGrid::OnItemSplitFromServer(UInv_InventoryItem* NewItem, UInv_InventoryItem* SourceItem)
{
	if (!IsValid(NewItem)) return;

	UE_LOG(LogInv, Log, TEXT("OnItemSplitFromServer: NewItem=%s, SourceItem=%s"),
		*NewItem->GetName(), SourceItem ? *SourceItem->GetName() : TEXT("null"));

	// Get the ItemVM for the new item
	UInv_InventoryVM* InvVM = InventoryComponent.IsValid() ? InventoryComponent->GetInventoryViewModel() : nullptr;
	UInv_ItemVM* NewItemVM = InvVM ? InvVM->FindViewModelForItem(NewItem) : nullptr;

	if (!NewItemVM)
	{
		UE_LOG(LogInv, Warning, TEXT("OnItemSplitFromServer: No ItemVM found for new item"));
		return;
	}

	// Get the slot index where the new item was placed (we'll pick it up from there)
	const int32 SlotIndex = NewItemVM->SlotIndex;

	// Remove the new item from container VM (it's now being held)
	if (ContainerVM)
	{
		ContainerVM->RemoveItem(NewItemVM);
	}

	// Use grid's HoverItem config for consistent pickup
	PickUpItemWithGridConfig(NewItemVM, SlotIndex);

	RefreshFromContainer();
}

void UInv_InventoryGrid::OnPopUpMenuDrop(int32 Index)
{
	UInv_InventoryItem* RightClickedItem = InventoryGridHelpers::GetItemAt(ContainerVM, Index);
	if (!IsValid(RightClickedItem)) return;

	PickupHoverItem(RightClickedItem, Index);
	DropItem();
}

void UInv_InventoryGrid::DropItem()
{
	UInv_HoverItem* CurrentHover = GetHoverItem();
	if (!IsValid(CurrentHover)) return;
	if (!IsValid(CurrentHover->GetInventoryItem())) return;
	if (!InventoryComponent.IsValid()) return;

	// Get references before clearing
	UInv_InventoryItem* ItemToDrop = CurrentHover->GetInventoryItem();
	int32 StackCount = CurrentHover->GetStackCount();
	UInv_ItemVM* ItemVM = CurrentHover->GetItemViewModel();

	// Remove ItemVM from container BEFORE clearing SelectionVM
	// This prevents OnSelectionPickedUpItemCleared from recreating the widget
	if (ContainerVM && ItemVM)
	{
		ContainerVM->RemoveItem(ItemVM);
	}

	// Now clear the hover item and SelectionVM state
	ClearHoverItem();
	if (UInv_SelectionVM* Selection = GetSelectionVM())
	{
		Selection->ClearPickedUpItem();
	}

	// Send drop request to server (item already removed from local container)
	InventoryComponent->Server_DropItem(ItemToDrop, StackCount);

	ShowCursor();
}

bool UInv_InventoryGrid::HasHoverItem() const
{
	// Check global hover item from InventoryStatics
	UInv_HoverItem* GlobalHover = UInv_InventoryStatics::GetGlobalHoverItem();
	return IsValid(GlobalHover) && GlobalHover->HasValidItem();
}

UInv_HoverItem* UInv_InventoryGrid::GetHoverItem() const
{
	// Return global hover item from InventoryStatics
	return UInv_InventoryStatics::GetGlobalHoverItem();
}

void UInv_InventoryGrid::OnPopUpMenuUse(int32 Index)
{
	UInv_InventoryItem* RightClickedItem = InventoryGridHelpers::GetItemAt(ContainerVM, Index);
	if (!IsValid(RightClickedItem)) return;

	const int32 OriginIndex = InventoryGridHelpers::GetOriginSlotAt(ContainerVM, Index);
	const int32 UseIndex = OriginIndex != INDEX_NONE ? OriginIndex : Index;
	const int32 CurrentStack = InventoryGridHelpers::GetStackCountAt(ContainerVM, UseIndex);
	const int32 NewStackCount = CurrentStack - 1;

	// Update the InventoryItem's stack count (authoritative source)
	RightClickedItem->SetTotalStackSize(NewStackCount);
	// Refresh the ViewModel to update UI bindings
	if (UInv_InventoryVM* InvViewModel = InventoryComponent.IsValid() ? InventoryComponent->GetInventoryViewModel() : nullptr)
	{
		if (UInv_ItemVM* ItemVM = InvViewModel->FindViewModelForItem(RightClickedItem))
		{
			ItemVM->RefreshFromSource();
		}
	}

	InventoryComponent->Server_ConsumeItem(RightClickedItem);

	if (NewStackCount <= 0)
	{
		RemoveItemFromGrid(RightClickedItem, Index);
	}
}

void UInv_InventoryGrid::OnInventoryMenuOpened(bool bOpen)
{
	if (!bOpen)
	{
		PutHoverItemBack();
	}
}

void UInv_InventoryGrid::OnItemPopUpClosed()
{
	// Clear our reference to allow creating new popups
	ItemPopUp = nullptr;
	PopupSlotIndex = INDEX_NONE;
}

void UInv_InventoryGrid::PickupHoverItem(UInv_InventoryItem* ClickedInventoryItem, const int32 GridIndex)
{
	// Clear description panel since we're picking up the item
	UInv_InventoryStatics::ItemUnHovered(GetOwningPlayer());

	// Get the ItemVM BEFORE removing from grid (needed for pickup)
	UInv_ItemVM* ItemVM = ContainerVM ? ContainerVM->FindItemVM(ClickedInventoryItem) : nullptr;
	if (!ItemVM)
	{
		UE_LOG(LogInv, Warning, TEXT("PickupHoverItem: Could not find ItemVM for %s"),
			ClickedInventoryItem ? *ClickedInventoryItem->GetName() : TEXT("nullptr"));
		return;
	}

	// Save grid size before removing (needed to clear slot visuals)
	FIntPoint ItemGridSize = ItemVM->GridSize;

	// Remove from grid visually and from container
	RemoveItemFromGrid(ClickedInventoryItem, GridIndex);

	// Explicitly clear the source slot visuals to Unoccupied
	if (ContainerVM)
	{
		ContainerVM->ClearItemSlotVisuals(GridIndex, ItemGridSize);
	}

	// Use centralized pickup system with our HoverItem configuration
	PickUpItemWithGridConfig(ItemVM, GridIndex);
}

void UInv_InventoryGrid::PickUpItemWithGridConfig(UInv_ItemVM* ItemVM, int32 SourceSlotIndex)
{
	if (!ItemVM) return;

	// Get tile size and multiplier from InventoryComponent if available, otherwise use grid's TileSize
	float HoverTileSize = TileSize;
	float HoverSizeMultiplier = 1.0f;
	if (InventoryComponent.IsValid())
	{
		HoverTileSize = InventoryComponent->GetHoverItemTileSize();
		HoverSizeMultiplier = InventoryComponent->GetHoverItemSizeMultiplier();
	}

	// Use the grid's HoverItemClass if available, otherwise fall back to settings
	if (HoverItemClass)
	{
		UInv_InventoryStatics::PickUpItemWithConfig(this, ItemVM, HoverItemClass, HoverTileSize, HoverSizeMultiplier, SourceSlotIndex);
	}
	else
	{
		// Fallback to settings-based pickup
		UInv_InventoryStatics::PickUpItem(this, ItemVM, SourceSlotIndex);
	}
}

void UInv_InventoryGrid::AssignHoverItem(UInv_InventoryItem* InventoryItem, const int32 GridIndex, const int32 PreviousGridIndex)
{
	AssignHoverItem(InventoryItem);

	HoverItem->SetPreviousGridIndex(PreviousGridIndex);
}

void UInv_InventoryGrid::AssignHoverItem(UInv_InventoryItem* InventoryItem)
{
	if (!IsValid(HoverItem))
	{
		HoverItem = CreateWidget<UInv_HoverItem>(GetOwningPlayer(), HoverItemClass);
	}

	// Get tile size and multiplier from InventoryComponent if available, otherwise use grid's TileSize
	float HoverTileSize = TileSize;
	float HoverSizeMultiplier = 1.0f;
	if (InventoryComponent.IsValid())
	{
		HoverTileSize = InventoryComponent->GetHoverItemTileSize();
		HoverSizeMultiplier = InventoryComponent->GetHoverItemSizeMultiplier();
	}

	// Set the tile size and multiplier so the widget can calculate its proper size
	HoverItem->SetTileSize(HoverTileSize);
	HoverItem->SetSizeMultiplier(HoverSizeMultiplier);

	// Get ItemViewModel from InventoryViewModel
	if (UInv_InventoryVM* InvViewModel = InventoryComponent.IsValid() ? InventoryComponent->GetInventoryViewModel() : nullptr)
	{
		if (UInv_ItemVM* ItemVM = InvViewModel->FindViewModelForItem(InventoryItem))
		{
			HoverItem->SetItemViewModel(ItemVM);
		}
	}

	GetOwningPlayer()->SetMouseCursorWidget(EMouseCursor::Default, HoverItem);

	// Register with InventoryStatics so ClearPickedUpItem can find it
	UInv_InventoryStatics::SetGlobalHoverItem(HoverItem);
}

void UInv_InventoryGrid::AssignHoverItem(UInv_ItemVM* ItemVM)
{
	if (!ItemVM) return;

	if (!IsValid(HoverItem))
	{
		HoverItem = CreateWidget<UInv_HoverItem>(GetOwningPlayer(), HoverItemClass);
	}

	// Get tile size and multiplier from InventoryComponent if available, otherwise use grid's TileSize
	float HoverTileSize = TileSize;
	float HoverSizeMultiplier = 1.0f;
	if (InventoryComponent.IsValid())
	{
		HoverTileSize = InventoryComponent->GetHoverItemTileSize();
		HoverSizeMultiplier = InventoryComponent->GetHoverItemSizeMultiplier();
	}

	// Set the tile size and multiplier so the widget can calculate its proper size
	HoverItem->SetTileSize(HoverTileSize);
	HoverItem->SetSizeMultiplier(HoverSizeMultiplier);

	// Use the provided ItemVM directly (no lookup needed)
	HoverItem->SetItemViewModel(ItemVM);

	GetOwningPlayer()->SetMouseCursorWidget(EMouseCursor::Default, HoverItem);

	// Register with InventoryStatics so ClearPickedUpItem can find it
	UInv_InventoryStatics::SetGlobalHoverItem(HoverItem);
}

void UInv_InventoryGrid::OnHide()
{
	PutHoverItemBack();

	// Clear selection state when inventory is hidden
	if (UInv_SelectionVM* Selection = GetSelectionVM())
	{
		Selection->ClearSelection();
	}
}

void UInv_InventoryGrid::RemoveItemFromGrid(UInv_InventoryItem* InventoryItem, const int32 GridIndex)
{
	// Get the ItemVM for this item
	UInv_InventoryVM* InvVM = InventoryComponent.IsValid() ? InventoryComponent->GetInventoryViewModel() : nullptr;
	UInv_ItemVM* ItemVM = InvVM ? InvVM->FindViewModelForItem(InventoryItem) : nullptr;

	UE_LOG(LogInv, Log, TEXT("RemoveItemFromGrid: Item=%s, GridIndex=%d, InvVM=%p, ItemVM=%s, ContainerVM=%p, InvVM->ItemContainer=%p"),
		InventoryItem ? *InventoryItem->GetName() : TEXT("null"),
		GridIndex,
		InvVM,
		ItemVM ? *ItemVM->GetDisplayName().ToString() : TEXT("null"),
		ContainerVM.Get(),
		InvVM ? InvVM->GetItemContainer() : nullptr);

	// Verify ContainerVM matches InventoryVM's ItemContainer
	if (InvVM && ContainerVM && InvVM->GetItemContainer() != ContainerVM)
	{
		UE_LOG(LogInv, Error, TEXT("RemoveItemFromGrid: MISMATCH! Grid's ContainerVM (%p) is different from InvVM->GetItemContainer() (%p)"),
			ContainerVM.Get(), InvVM->GetItemContainer());
	}

	// Remove item from ContainerVM (this clears the GridSlotVMs automatically)
	if (ContainerVM && ItemVM)
	{
		ContainerVM->RemoveItem(ItemVM);
	}

	// Find and remove the SlottedItem widget
	UInv_SlottedItem* FoundSlottedItem = FindSlottedItemForInventoryItem(InventoryItem);
	if (FoundSlottedItem)
	{
		if (ItemVM)
		{
			ItemVMToWidgetMap.Remove(ItemVM);
		}
		FoundSlottedItem->RemoveFromParent();
	}
}

FVector2D UInv_InventoryGrid::GetDrawSize(const FInv_GridFragment* GridFragment) const
{
	const float IconTileWidth = TileSize - GridFragment->GetGridPadding() * 2;
	return GridFragment->GetGridSize() * IconTileWidth;
}

FVector2D UInv_InventoryGrid::GetDrawSize(const UInv_ItemVM* ItemVM) const
{
	const float ItemPadding = ItemVM ? ItemVM->GridPadding : 0.0f;
	const FIntPoint Size = ItemVM ? ItemVM->GridSize : FIntPoint(1, 1);
	const float IconTileWidth = TileSize - ItemPadding * 2;
	return FVector2D(Size) * IconTileWidth;
}

bool UInv_InventoryGrid::IsRightClick(const FPointerEvent& MouseEvent) const
{
	return  MouseEvent.GetEffectingButton() == EKeys::RightMouseButton;
}

bool UInv_InventoryGrid::IsLeftClick(const FPointerEvent& MouseEvent) const
{
	return  MouseEvent.GetEffectingButton() == EKeys::LeftMouseButton;
}

// ============================================
// Focus Navigation Implementation
// ============================================

UInv_InteractiveSlot* UInv_InventoryGrid::GetFirstFocusableSlot() const
{
	if (GridSlots.Num() > 0 && GridSlots.IsValidIndex(0))
	{
		return GridSlots[0];
	}
	return nullptr;
}

void UInv_InventoryGrid::NavigateToSlot(int32 SlotIndex)
{
	if (!GridSlots.IsValidIndex(SlotIndex)) return;

	UInv_InteractiveSlot* TargetSlot = GridSlots[SlotIndex];
	if (TargetSlot)
	{
		TargetSlot->SetFocus();
	}
}

void UInv_InventoryGrid::NavigateInDirection(EUINavigation Direction)
{
	if (FocusedSlotIndex == INDEX_NONE)
	{
		// If nothing focused, focus first slot
		NavigateToSlot(0);
		return;
	}

	const int32 TargetIndex = CalculateNavigationTarget(FocusedSlotIndex, Direction);
	if (TargetIndex != INDEX_NONE && TargetIndex != FocusedSlotIndex)
	{
		NavigateToSlot(TargetIndex);
	}
}

int32 UInv_InventoryGrid::CalculateNavigationTarget(int32 FromIndex, EUINavigation Direction) const
{
	if (!GridSlots.IsValidIndex(FromIndex)) return INDEX_NONE;

	const int32 CurrentRow = FromIndex / Columns;
	const int32 CurrentCol = FromIndex % Columns;

	int32 TargetRow = CurrentRow;
	int32 TargetCol = CurrentCol;

	switch (Direction)
	{
	case EUINavigation::Left:
		TargetCol = FMath::Max(0, CurrentCol - 1);
		break;
	case EUINavigation::Right:
		TargetCol = FMath::Min(Columns - 1, CurrentCol + 1);
		break;
	case EUINavigation::Up:
		TargetRow = FMath::Max(0, CurrentRow - 1);
		break;
	case EUINavigation::Down:
		TargetRow = FMath::Min(Rows - 1, CurrentRow + 1);
		break;
	default:
		return FromIndex;
	}

	const int32 TargetIndex = TargetRow * Columns + TargetCol;
	return GridSlots.IsValidIndex(TargetIndex) ? TargetIndex : FromIndex;
}

void UInv_InventoryGrid::SelectFocusedSlot()
{
	if (FocusedSlotIndex == INDEX_NONE) return;
	if (!GridSlots.IsValidIndex(FocusedSlotIndex)) return;

	// Simulate a left-click on the focused slot
	OnGridSlotClicked(FocusedSlotIndex, FPointerEvent());
}

void UInv_InventoryGrid::ShowContextMenuForFocusedSlot()
{
	if (FocusedSlotIndex == INDEX_NONE) return;
	if (!GridSlots.IsValidIndex(FocusedSlotIndex)) return;

	// Check if there's an item at this slot via ContainerVM
	if (ContainerVM && ContainerVM->IsSlotOccupied(FocusedSlotIndex))
	{
		CreateItemPopUp(FocusedSlotIndex);
	}
}

void UInv_InventoryGrid::OnSlotClicked(int32 GridIndex)
{
	UInv_SelectionVM* Selection = GetSelectionVM();

	// If we have a HoverItem (holding an item), handle placement/swap
	if (HasHoverItem())
	{
		// Check if slot is occupied
		UInv_InventoryItem* ItemAtSlot = InventoryGridHelpers::GetItemAt(ContainerVM, GridIndex);

		if (ItemAtSlot)
		{
			// Slot has an item - try to stack or swap
			FPointerEvent DummyEvent;
			OnSlottedItemClicked(GridIndex, DummyEvent);
		}
		else
		{
			// Slot is empty - place the item
			PutDownOnIndex(GridIndex);
		}
		return;
	}

	// Not holding anything - try to pick up item from this slot
	UInv_InventoryItem* ItemInSlot = InventoryGridHelpers::GetItemAt(ContainerVM, GridIndex);
	if (ItemInSlot && Selection)
	{
		PickupHoverItem(ItemInSlot, GridIndex);
	}
}

void UInv_InventoryGrid::OnSlotFocused(int32 GridIndex)
{
	FocusedSlotIndex = GridIndex;

	// Visual state updates only - no placement logic here
	if (UInv_GridSlotVM* SlotVM = GetSlotVM(GridIndex))
	{
		SlotVM->SetSlotState(EInv_GridSlotState::Selected);
		SlotVM->SetFocused(true);

		// Update selected item for description panel
		if (SlotVM->HasDisplayedItem())
		{
			if (UInv_InventoryItem* Item = InventoryGridHelpers::GetItemAt(ContainerVM, GridIndex))
			{
				UInv_InventoryStatics::ItemHovered(GetOwningPlayer(), Item);
			}

			// Set selected item in SelectionVM for description panel binding
			if (UInv_SelectionVM* Selection = GetSelectionVM())
			{
				if (UInv_ItemVM* ItemVM = ContainerVM ? ContainerVM->GetItemAtSlot(GridIndex) : nullptr)
				{
					Selection->SetSelectedItem(ItemVM);
				}
			}
		}
	}
}

void UInv_InventoryGrid::OnSlotUnfocused(int32 GridIndex)
{
	if (FocusedSlotIndex == GridIndex)
	{
		FocusedSlotIndex = INDEX_NONE;
	}

	// Restore slot appearance
	if (!HasHoverItem())
	{
		// Update slot visual state via GridSlotVM
		if (UInv_GridSlotVM* SlotVM = GetSlotVM(GridIndex))
		{
			// Check if slot has a displayed item (respects display filter)
			// OccupyingItem is only set for items that pass the display filter
			const bool bHasVisibleItem = SlotVM->HasDisplayedItem();
			SlotVM->SetSlotState(bHasVisibleItem ? EInv_GridSlotState::Occupied : EInv_GridSlotState::Unoccupied);
			SlotVM->SetFocused(false);

			// Only call ItemUnHovered if this slot actually had a displayed item
			if (bHasVisibleItem)
			{
				UInv_InventoryStatics::ItemUnHovered(GetOwningPlayer());
			}
		}
	}
}

void UInv_InventoryGrid::OnSlotContextAction(int32 GridIndex, UInv_ItemVM* ItemVM)
{
	UE_LOG(LogInv, Log, TEXT("OnSlotContextAction: GridIndex=%d, ItemVM=%s, ContainerVM=%s"),
		GridIndex,
		ItemVM ? *ItemVM->GetDisplayName().ToString() : TEXT("nullptr"),
		IsValid(ContainerVM) ? TEXT("valid") : TEXT("INVALID"));

	// Context action (right-click) on a slot - show popup if there's an item
	if (!ItemVM)
	{
		// No item passed directly, check via ContainerVM
		if (!IsValid(ContainerVM))
		{
			UE_LOG(LogInv, Warning, TEXT("OnSlotContextAction: ContainerVM is invalid, cannot show popup"));
			return;
		}
		if (!ContainerVM->IsSlotOccupied(GridIndex))
		{
			UE_LOG(LogInv, Log, TEXT("OnSlotContextAction: Slot %d is not occupied, skipping popup"), GridIndex);
			return;
		}
	}

	UE_LOG(LogInv, Log, TEXT("OnSlotContextAction: Proceeding to CreateItemPopUp for GridIndex=%d"), GridIndex);
	// Create and show popup for this slot
	CreateItemPopUp(GridIndex);
}

void UInv_InventoryGrid::SetupSlotNavigation()
{
	// CommonUI handles navigation automatically through the focus system
	// The grid slots are UCommonButtonBase which support focus navigation
	// This method can be extended for custom navigation rules if needed
}

void UInv_InventoryGrid::ClearFocusedSlot()
{
	// Clear the currently focused slot's state
	if (FocusedSlotIndex != INDEX_NONE)
	{
		if (UInv_GridSlotVM* SlotVM = GetSlotVM(FocusedSlotIndex))
		{
			SlotVM->SetFocused(false);
		}
		FocusedSlotIndex = INDEX_NONE;
	}

	// Clear hover/selection state through SelectionVM (handles multi-slot highlighting)
	if (UInv_SelectionVM* Selection = GetSelectionVM())
	{
		Selection->SetHoveredSlotByOrigin(INDEX_NONE);

		if (!Selection->HasPickedUpItem())
		{
			Selection->SetSelectedItem(nullptr);
		}
	}
}

void UInv_InventoryGrid::NativeOnMouseLeave(const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseLeave(InMouseEvent);

	// Clear any focused/selected slot state when mouse leaves the grid
	ClearFocusedSlot();
}

void UInv_InventoryGrid::SetLayoutMode(EInv_LayoutMode InLayoutMode)
{
	LayoutMode = InLayoutMode;

	// Update ContainerVM's layout mode if bound
	if (ContainerVM)
	{
		ContainerVM->LayoutMode = LayoutMode;
		RefreshFromContainer();
	}
}

// ============================================
// MVVM Integration Implementation
// ============================================

void UInv_InventoryGrid::SetCategoryTag(const FGameplayTag& InCategoryTag)
{
	CategoryTag = InCategoryTag;

	// Forward to ContainerVM's display filter if bound
	if (ContainerVM)
	{
		ContainerVM->SetCategoryFilter(CategoryTag);

		// Refresh grid to show/hide items based on new filter
		RefreshFromContainer();
	}
}

void UInv_InventoryGrid::SetContainerVM(UInv_ItemContainerVM* InContainerVM)
{
	UE_LOG(LogInv, Log, TEXT("SetContainerVM: Setting ContainerVM to %p (SlotCount: %d)"),
		InContainerVM, InContainerVM ? InContainerVM->GetSlotCount() : 0);

	ContainerVM = InContainerVM;

	if (ContainerVM)
	{
		// Bind GridSlot widgets to their corresponding GridSlotVMs
		const TArray<TObjectPtr<UInv_GridSlotVM>>& SlotVMs = ContainerVM->Slots;
		for (int32 i = 0; i < GridSlots.Num() && i < SlotVMs.Num(); ++i)
		{
			if (GridSlots[i] && SlotVMs[i])
			{
				GridSlots[i]->SetViewModel(SlotVMs[i]);
			}
		}

		UE_LOG(LogInv, Log, TEXT("SetContainerVM: Bound %d GridSlots to GridSlotVMs (Columns: %d)"),
			FMath::Min(GridSlots.Num(), SlotVMs.Num()), Columns);

		// Apply current CategoryTag filter to the new container
		if (CategoryTag.IsValid())
		{
			ContainerVM->SetCategoryFilter(CategoryTag);
		}

		// Sync layout mode and grid columns from widget to ContainerVM
		ContainerVM->LayoutMode = LayoutMode;
		ContainerVM->GridColumns = Columns;

		// Update SelectionVM with active container
		// Note: For shared containers (chests), set bIsShared = true
		if (UInv_SelectionVM* Selection = GetSelectionVM())
		{
			Selection->SetActiveContainer(ContainerVM, /*bIsShared=*/ false);
		}

		// Initial refresh
		RefreshFromContainer();

		// Call Blueprint event for additional setup
		OnContainerViewModelSet(ContainerVM);
	}
}

UInv_SelectionVM* UInv_InventoryGrid::GetSelectionVM()
{
	// Lazy initialization from UIManagerSubsystem
	if (!SelectionVM)
	{
		if (ULocalPlayer* LocalPlayer = GetOwningLocalPlayer())
		{
			if (UInv_UIManagerSubsystem* UIManager = LocalPlayer->GetSubsystem<UInv_UIManagerSubsystem>())
			{
				SelectionVM = UIManager->GetSelectionVM();
			}
		}
	}
	return SelectionVM;
}

UInv_GridSlotVM* UInv_InventoryGrid::GetSlotVM(int32 SlotIndex) const
{
	if (ContainerVM && ContainerVM->Slots.IsValidIndex(SlotIndex))
	{
		return ContainerVM->Slots[SlotIndex];
	}
	return nullptr;
}

void UInv_InventoryGrid::RefreshFromContainer()
{
	if (!ContainerVM)
	{
		return;
	}

	// Get the filtered display items from ContainerVM (ItemVM is source of truth)
	TArray<UInv_ItemVM*> DisplayItems = ContainerVM->GetDisplayItems();

	UE_LOG(LogInv, Log, TEXT("RefreshFromContainer: Showing %d items matching category filter out of %d widgets (LayoutMode: %s)"),
		DisplayItems.Num(), ItemVMToWidgetMap.Num(),
		ContainerVM->LayoutMode == EInv_LayoutMode::UseStoredPositions ? TEXT("UseStoredPositions") : TEXT("AutoFlow"));

	// First, hide all widgets and reset all slot states to Unoccupied
	for (auto& Pair : ItemVMToWidgetMap)
	{
		if (Pair.Value)
		{
			Pair.Value->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	// Reset all grid slots to Unoccupied state
	for (UInv_InteractiveSlot* GridSlot : GridSlots)
	{
		if (GridSlot)
		{
			if (UInv_GridSlotVM* SlotVM = GetSlotVM(GridSlot->GetTileIndex()))
			{
				SlotVM->SetSlotState(EInv_GridSlotState::Unoccupied);
			}
		}
	}

	// Track display index for AutoFlow mode
	int32 DisplaySlotIndex = 0;

	for (UInv_ItemVM* ItemVM : DisplayItems)
	{
		if (!ItemVM) continue;

		UInv_SlottedItem* SlottedItem = ItemVMToWidgetMap.FindRef(ItemVM);
		if (!SlottedItem) continue;

		// Show the widget
		SlottedItem->SetVisibility(ESlateVisibility::Visible);

		// Determine position based on layout mode
		int32 PositionIndex;
		if (ContainerVM->LayoutMode == EInv_LayoutMode::UseStoredPositions)
		{
			// Use the item's actual slot position from the ViewModel
			PositionIndex = ItemVM->SlotIndex;
		}
		else
		{
			// AutoFlow: position sequentially
			PositionIndex = DisplaySlotIndex;
			DisplaySlotIndex += 1;
		}

		// Reposition widget
		if (UCanvasPanelSlot* CanvasSlot = UWidgetLayoutLibrary::SlotAsCanvasSlot(SlottedItem))
		{
			FVector2D DisplayPos = UInv_WidgetUtils::GetPositionFromIndex(PositionIndex, Columns) * TileSize;

			// Add padding from item's grid fragment
			DisplayPos += FVector2D(ItemVM->GridPadding);

			CanvasSlot->SetPosition(DisplayPos);
		}

		// Update the widget's grid index to match its position
		// This is important for hover/click handling
		SlottedItem->SetGridIndex(PositionIndex);

		// Mark the slots occupied by this item
		const FIntPoint GridSize = ItemVM->GridSize;
		UInv_InventoryStatics::ForEach2D(GridSlots, PositionIndex, GridSize, Columns, [this](UInv_InteractiveSlot* GridSlot)
		{
			if (GridSlot)
			{
				if (UInv_GridSlotVM* SlotVM = GetSlotVM(GridSlot->GetTileIndex()))
				{
					SlotVM->SetSlotState(EInv_GridSlotState::Occupied);
				}
			}
		});
	}
}

UInv_SlottedItem* UInv_InventoryGrid::FindSlottedItemForInventoryItem(UInv_InventoryItem* Item) const
{
	if (!Item) return nullptr;

	for (const auto& Pair : ItemVMToWidgetMap)
	{
		if (UInv_ItemVM* ItemVM = Pair.Key)
		{
			if (ItemVM->GetInventoryItem() == Item)
			{
				return Pair.Value;
			}
		}
	}
	return nullptr;
}

// ============================================
// SelectionVM Event Handlers
// ============================================

void UInv_InventoryGrid::OnSelectionPickedUpItemCleared(UInv_ItemVM* ItemVM)
{
	if (!ItemVM) return;

	UInv_InventoryItem* Item = ItemVM->GetInventoryItem();

	// Clear HoverItem
	ClearHoverItem();

	// Only recreate the SlottedItem widget if:
	// - Item is still in the container (prevents duplication when dropping - item is removed from inventory)
	// - Item is NOT equipped (prevents duplication when equipping - item goes to equip slot)
	// - Widget doesn't already exist for this ItemVM
	// - Item has an icon to display
	bool bItemStillInContainer = ContainerVM && ContainerVM->ContainsItem(ItemVM);
	bool bItemIsEquipped = ItemVM->bIsEquipped;

	if (bItemStillInContainer && !bItemIsEquipped && Item && !ItemVMToWidgetMap.Contains(ItemVM) && ItemVM->Icon)
	{
		UInv_SlottedItem* SlottedItem = CreateSlottedItem(Item, ItemVM->bIsStackable, ItemVM->StackCount, ItemVM->SlotIndex);
		AddSlottedItemToCanvas(ItemVM->SlotIndex, ItemVM, SlottedItem);
		ItemVMToWidgetMap.Add(ItemVM, SlottedItem);
	}

	RefreshFromContainer();
}

void UInv_InventoryGrid::OnSelectionItemPickedUp(UInv_ItemVM* ItemVM)
{
	// This is called when SelectionVM broadcasts OnItemPickedUp
	// The GlobalHoverItem is created by InventoryStatics::PickUpItem
	// We just need to clean up the SlottedItem widget in this grid

	if (!ItemVM) return;

	UE_LOG(LogInv, Log, TEXT("OnSelectionItemPickedUp: Cleaning up SlottedItem for %s"),
		*ItemVM->GetDisplayName().ToString());

	// Remove the SlottedItem widget from our grid
	if (UInv_SlottedItem* SlottedItem = ItemVMToWidgetMap.FindRef(ItemVM))
	{
		SlottedItem->RemoveFromParent();
		ItemVMToWidgetMap.Remove(ItemVM);
	}

	// Clear any local HoverItem we might have (legacy cleanup)
	if (IsValid(HoverItem))
	{
		ClearHoverItem();
	}

	RefreshFromContainer();
}
