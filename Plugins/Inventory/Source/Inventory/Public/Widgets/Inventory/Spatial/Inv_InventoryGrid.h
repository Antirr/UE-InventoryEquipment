#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Types/SlateEnums.h"
#include "Types/Inv_GridTypes.h"
#include "GameplayTagContainer.h"

#include "Inv_InventoryGrid.generated.h"

class UInv_ItemPopUp;
class UInv_HoverItem;
struct FInv_ImageFragment;
struct FInv_GridFragment;
struct FInv_ItemManifest;
class UInv_SlottedItem;
class UInv_ItemComponent;
class UInv_InventoryItem;
class UInv_InventoryComponent;
class UInv_GridSlotVM;
class UInv_ItemContainerVM;
class UInv_ItemVM;
class UInv_GridSlot;
class UInv_InteractiveSlot;
enum class EInv_GridSlotState : uint8;
class UCanvasPanel;
class UWrapBox;
class UOverlay;
class UInv_SelectionVM;
class UInv_ItemPopUpVM;

/**
 * Grid widget for spatial inventory display.
 * Supports both mouse interaction and keyboard/gamepad focus navigation.
 */
UCLASS()
class INVENTORY_API UInv_InventoryGrid : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual void NativeOnMouseLeave(const FPointerEvent& InMouseEvent) override;

	FInv_SlotAvailabilityResult HasRoomForItem(const UInv_ItemComponent* ItemComponent);

	// ============================================
	// MVVM Integration (New API)
	// ============================================

	/**
	 * Get the category tag filter for this grid.
	 * Empty tag = show all items from ContainerVM.
	 */
	UFUNCTION(BlueprintPure, Category = "Inventory|MVVM")
	FGameplayTag GetCategoryTag() const { return CategoryTag; }

	/**
	 * Set the category filter for this grid.
	 * Updates the bound ContainerVM's CategoryFilter.
	 * @param InCategoryTag Category to filter by (empty = show all)
	 */
	UFUNCTION(BlueprintCallable, Category = "Inventory|MVVM")
	void SetCategoryTag(const FGameplayTag& InCategoryTag);

	/**
	 * Get the container this grid is bound to.
	 */
	UFUNCTION(BlueprintPure, Category = "Inventory|MVVM")
	UInv_ItemContainerVM* GetContainerVM() const { return ContainerVM; }

	/**
	 * Bind this grid to display items from a container.
	 * Call this to switch categories or display different inventories.
	 * @param InContainerVM The container to bind to
	 */
	UFUNCTION(BlueprintCallable, Category = "Inventory|MVVM")
	void SetContainerVM(UInv_ItemContainerVM* InContainerVM);

	/**
	 * Blueprint event called when ContainerVM is set.
	 * Implement in Blueprint for additional setup after container binding.
	 */
	UFUNCTION(BlueprintImplementableEvent, Category = "Inventory|MVVM", meta = (DisplayName = "On Container ViewModel Set"))
	void OnContainerViewModelSet(UInv_ItemContainerVM* InContainerVM);

	/**
	 * Refresh the grid display from the current ContainerVM.
	 * Uses DisplayIndices for filtered/sorted view.
	 */
	UFUNCTION(BlueprintCallable, Category = "Inventory|MVVM")
	void RefreshFromContainer();

	UFUNCTION()
	void AddItem(UInv_InventoryItem* Item);

	/** Sync all existing items from the InventoryComponent - call this after grid is ready */
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void SyncExistingItems();

	void ShowCursor();
	void HideCursor();

	void SetOwningCanvas(UCanvasPanel* OwningCanvas);
	void DropItem();

	void ClearHoverItem();
	bool HasHoverItem() const;
	UInv_HoverItem* GetHoverItem() const;
	void AssignHoverItem(UInv_InventoryItem* InventoryItem);
	void AssignHoverItem(UInv_ItemVM* ItemVM);
	float GetTileSize() const { return TileSize; }
	void OnHide();

	// ============================================
	// Focus Navigation (for keyboard/gamepad)
	// ============================================

	/** Get the first focusable grid slot */
	UFUNCTION(BlueprintCallable, Category = "Inventory|Navigation")
	UInv_InteractiveSlot* GetFirstFocusableSlot() const;

	/** Get the currently focused slot index, or INDEX_NONE if none */
	UFUNCTION(BlueprintCallable, Category = "Inventory|Navigation")
	int32 GetFocusedSlotIndex() const { return FocusedSlotIndex; }

	/** Navigate to a specific slot by index */
	UFUNCTION(BlueprintCallable, Category = "Inventory|Navigation")
	void NavigateToSlot(int32 SlotIndex);

	/** Navigate in a direction from current focus */
	UFUNCTION(BlueprintCallable, Category = "Inventory|Navigation")
	void NavigateInDirection(EUINavigation Direction);

	/** Select/click the currently focused slot */
	UFUNCTION(BlueprintCallable, Category = "Inventory|Navigation")
	void SelectFocusedSlot();

	/** Show context menu for focused slot (right-click equivalent) */
	UFUNCTION(BlueprintCallable, Category = "Inventory|Navigation")
	void ShowContextMenuForFocusedSlot();

	/**
	 * Clear the currently focused/selected slot state.
	 * Call this when focus leaves the grid (e.g., mouse leaves, focus moves to parent).
	 */
	UFUNCTION(BlueprintCallable, Category = "Inventory|Navigation")
	void ClearFocusedSlot();

	// ============================================
	// Layout Configuration
	// ============================================

	/** Get the current layout mode */
	UFUNCTION(BlueprintPure, Category = "Inventory|Layout")
	EInv_LayoutMode GetLayoutMode() const { return LayoutMode; }

	/**
	 * Set the layout mode for this grid.
	 * UseStoredPositions: Items display at their actual slot positions
	 * AutoFlow: Items display sequentially (compact layout)
	 */
	UFUNCTION(BlueprintCallable, Category = "Inventory|Layout")
	void SetLayoutMode(EInv_LayoutMode InLayoutMode);

private:
	TWeakObjectPtr<UInv_InventoryComponent> InventoryComponent;
	TWeakObjectPtr<UCanvasPanel> OwningCanvasPanel;
	
	void ConstructGrid();

	FInv_SlotAvailabilityResult HasRoomForItem(const UInv_InventoryItem* Item, const int32 StackAmountOverride = -1);
	FInv_SlotAvailabilityResult HasRoomForItem(const FInv_ItemManifest& Manifest, const int32 StackAmountOverride = -1);
	void AddItemToIndices(const FInv_SlotAvailabilityResult& Result, UInv_InventoryItem* NewItem);
	bool MatchesCategory(const UInv_InventoryItem* Item) const;
	FVector2D GetDrawSize(const FInv_GridFragment* GridFragment) const;
	FVector2D GetDrawSize(const UInv_ItemVM* ItemVM) const;
	void AddItemAtIndex(UInv_InventoryItem* Item, const int32 Index, const bool bStackable, const int32 StackAmount);
	UInv_SlottedItem* CreateSlottedItem(UInv_InventoryItem* Item, const bool bStackable, const int32 StackAmount, const int32 Index);
	void AddSlottedItemToCanvas(const int32 Index, const FInv_GridFragment* GridFragment, UInv_SlottedItem* SlottedItem) const;
	void AddSlottedItemToCanvas(const int32 Index, const UInv_ItemVM* ItemVM, UInv_SlottedItem* SlottedItem) const;
	void UpdateGridSlots(UInv_InventoryItem* NewItem, const int32 Index, bool bStackableItem, const int32 StackAmount);
	bool IsIndexClaimed(const TSet<int32>& CheckedIndices, const int32 Index) const;
	bool HasRoomAtIndex(const UInv_InteractiveSlot* Slot, const FIntPoint& Dimensions, TSet<int32>& CheckedIndices, TSet<int32>& OutTentativelyClaimed, const FGameplayTag& ItemType, const int32 MaxStackSize);
	FIntPoint GetItemDimensions(const FInv_ItemManifest& Manifest) const;
	bool CheckSlotConstraints(const UInv_InteractiveSlot* Slot, const UInv_InteractiveSlot* SubSlot, const TSet<int32>& CheckedIndices, TSet<int32>& OutTentativelyClaimed, const FGameplayTag& ItemType, const int32 MaxStackSize) const;
	bool HasValidItem(const UInv_InteractiveSlot* Slot) const;
	bool IsUpperLeftSlot(const UInv_InteractiveSlot* Slot, const UInv_InteractiveSlot* SubSlot) const;
	bool DoesItemTypeMatch(const UInv_InventoryItem* SubItem, const FGameplayTag& ItemType) const;
	bool IsInGridBounds(const int32 StartIndex, const FIntPoint& ItemDimensions) const;
	int32 DetermineFillAmountForSlot(const bool bStackable, const int32 MaxStackSize, const int32 AmountToFill, const UInv_InteractiveSlot* Slot) const;
	int32 GetStackAmount(const UInv_InteractiveSlot* Slot) const;
	bool IsRightClick(const FPointerEvent& MouseEvent) const;
	bool IsLeftClick(const FPointerEvent& MouseEvent) const;
	void PickupHoverItem(UInv_InventoryItem* ClickedInventoryItem, const int32 GridIndex);
	void AssignHoverItem(UInv_InventoryItem* InventoryItem, const int32 GridIndex, const int32 PreviousGridIndex);
	void RemoveItemFromGrid(UInv_InventoryItem* InventoryItem, const int32 GridIndex);
	void UpdateTileParameters(const FVector2D& CanvasPos, const FVector2D& MousePos);
	FIntPoint CalculateHoveredCoordinates(const FVector2D& CanvasPos, const FVector2D& MousePos) const;
	EInv_TileQuadrant CalulateTileQuadrant(const FVector2D& CanvasPos, const FVector2D& MousePos) const;
	void OnTileParametersUpdated(const FInv_TileParameters& Parameters);
	FIntPoint CalculateStartingCoordinate(const FIntPoint& Coordinate, const FIntPoint& Dimensions, const EInv_TileQuadrant Quadrant) const;
	FInv_SpaceQuaryResult CheckHoverPosition(const FIntPoint& Position, const FIntPoint& Dimensions);
	bool CursorExitedCanvas(const FVector2D& BoundaryPos, const FVector2D& BoundarySize, const FVector2D& Location);
	void HighlightSlots(const int32 Index, const FIntPoint& Dimensions);
	void UnHighlightSlots(const int32 Index, const FIntPoint& Dimensions);
	void ChangeHoverType(const int32 Index, const FIntPoint& Dimensions, EInv_GridSlotState GridSlotState);
	void PutDownOnIndex(const int32 Index);
	bool IsSameStackable(const UInv_InventoryItem* ClickedInventoryItem) const;
	void SwapWithHoveredItem(UInv_InventoryItem* ClickedInventoryItem, const int32 GridIndex);
	bool ShouldSwapStackCounts(const int32 RoomInClickedSlot, const int32 HoveredStackCount, const int32 MaxStackSize) const;
	void SwapStackCounts(const int32 ClickedStackCount, const int32 HoveredStackCount, const int32 GridIndex);
	bool ShouldConsumeHoveredItemStacks(const int32 HoveredStackCount, const int32 RoomInClickedSlot) const;
	void ConsumeHoveredItemStacks(const int32 ClickedStackCount, const int32 HoveredStackCount, const int32 GridIndex);
	bool ShouldFillInStack(const int32 RoomInClickedSlot, const int32 HoveredStackCount) const;
	void FillInStack(const int32 FillAmount, const int32 Remainder, const int32 GridIndex);
	void CreateItemPopUp(const int32 GridIndex);
	void PutHoverItemBack();

	/** Helper to pickup item using this grid's HoverItem configuration */
	void PickUpItemWithGridConfig(UInv_ItemVM* ItemVM, int32 SourceSlotIndex);

	UUserWidget* GetVisibleCursorWidget();
	UUserWidget* GetHiddenCursorWidget();

	UPROPERTY(EditAnywhere, Category = "Inventory")
	TSubclassOf<UUserWidget> VisibleCursorWidgetClass;
	UPROPERTY(EditAnywhere, Category = "Inventory")
	TSubclassOf<UUserWidget> HiddenCursorWidgetClass;

	UPROPERTY()
	TObjectPtr<UUserWidget> VisibleCursorWidget;
	UPROPERTY()
	TObjectPtr<UUserWidget> HiddenCursorWidget;

	UPROPERTY(EditAnywhere, Category = "Inventory")
	TSubclassOf<UInv_ItemPopUp> ItemPopupClass;

	UPROPERTY()
	TObjectPtr<UInv_ItemPopUp> ItemPopUp;

	UFUNCTION()
	void AddStacks(const FInv_SlotAvailabilityResult& Result);

	// Internal slot click handlers (called from grid slot interaction)
	void OnSlottedItemClicked(int32 GridIndex, const FPointerEvent& MouseEvent);
	void OnSlottedItemContextAction(int32 GridIndex);

	/** Handler for SlottedItem context action (right-click on item widget) */
	UFUNCTION()
	void HandleSlottedItemContextAction(UInv_SlottedItem* SlottedItem, UInv_ItemVM* ItemVM);

	/** Handler for SlottedItem click (left-click on item widget) - routes to proper pickup/swap logic */
	UFUNCTION()
	void HandleSlottedItemClicked(UInv_SlottedItem* SlottedItem);

	// Called when grid slot is clicked (for placing held items)
	void OnGridSlotClicked(int32 GridIndex, const FPointerEvent& MouseEvent);
	void OnGridSlotHovered(int32 GridIndex, const FPointerEvent& MouseEvent);
	void OnGridSlotUnHovered(int32 GridIndex, const FPointerEvent& MouseEvent);

	UFUNCTION()
	void OnPopUpMenuSplit(int32 SplitAmount, int32 Index);

	UFUNCTION()
	void OnPopUpMenuDrop(int32 Index);

	UFUNCTION()
	void OnPopUpMenuUse(int32 Index);

	UFUNCTION()
	void OnItemPopUpClosed();

	UFUNCTION()
	void OnInventoryMenuOpened(bool bOpen);

	// ============================================
	// InteractiveSlot Event Handlers
	// ============================================

	/** Handle slot click - pickup or placement logic */
	UFUNCTION()
	void OnSlotClicked(int32 GridIndex);

	/** Handle slot focus (hover) - visual updates only */
	UFUNCTION()
	void OnSlotFocused(int32 GridIndex);

	UFUNCTION()
	void OnSlotUnfocused(int32 GridIndex);

	/** Handle context action from InteractiveSlot - shows popup */
	UFUNCTION()
	void OnSlotContextAction(int32 GridIndex, UInv_ItemVM* ItemVM);
	
	// ============================================
	// MVVM Properties
	// ============================================

	/**
	 * Category tag filter for this grid.
	 * - Empty/Inventory.Item = show all items from ContainerVM
	 * - Specific tag (e.g., Inventory.Item.Weapon) = filter to that category
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (AllowPrivateAccess = "true", Categories = "Inventory.Item.Category"), Category = "Inventory|MVVM")
	FGameplayTag CategoryTag;

	/**
	 * Layout mode for item positioning.
	 * UseStoredPositions: Items at their grid positions
	 * AutoFlow: Items flow sequentially
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (AllowPrivateAccess = "true"), Category = "Inventory|Layout")
	EInv_LayoutMode LayoutMode = EInv_LayoutMode::UseStoredPositions;
	
	/** The container this grid displays (can be swapped dynamically) */
	UPROPERTY(BlueprintReadOnly, meta = (AllowPrivateAccess = "true"), Category = "Inventory|MVVM")
	TObjectPtr<UInv_ItemContainerVM> ContainerVM;

	/** Cached reference to the shared SelectionVM (obtained from UIManagerSubsystem) */
	UPROPERTY(Transient)
	TObjectPtr<UInv_SelectionVM> SelectionVM;

	/** Get the SelectionVM (lazy initialization from UIManagerSubsystem) */
	UInv_SelectionVM* GetSelectionVM();

	/** Helper to get GridSlotVM by index from ContainerVM (avoids widget storing VM) */
	UInv_GridSlotVM* GetSlotVM(int32 SlotIndex) const;

	// SelectionVM event handlers

	/** Called when picked up item is cleared - recreate SlottedItem if item is back in container */
	UFUNCTION()
	void OnSelectionPickedUpItemCleared(UInv_ItemVM* ItemVM);

	/** Called when an item is picked up - create HoverItem and remove SlottedItem */
	UFUNCTION()
	void OnSelectionItemPickedUp(UInv_ItemVM* ItemVM);

	/** Handler for when an item is split on the server - picks up the new item as hover */
	UFUNCTION()
	void OnItemSplitFromServer(UInv_InventoryItem* NewItem, UInv_InventoryItem* SourceItem);

	/** Array of GridSlots that make up the grid */
	UPROPERTY()
	TArray<TObjectPtr<UInv_InteractiveSlot>> GridSlots;

	/** Class to use for creating grid slots */
	UPROPERTY(EditAnywhere, Category = "Inventory")
	TSubclassOf<UInv_InteractiveSlot> GridSlotClass;

	/** ItemPopUpVM for the popup - created on demand */
	UPROPERTY()
	TObjectPtr<UInv_ItemPopUpVM> ItemPopUpVM;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UOverlay> Overlay_Root;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UCanvasPanel> Canvas;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWrapBox> Contents;

	UPROPERTY(EditAnywhere, Category = "Inventory")
	TSubclassOf<UInv_SlottedItem> SlottedItemClass;

	/** Map from ItemVM to SlottedItem widget - ItemVM is the key (source of truth) */
	UPROPERTY()
	TMap<TObjectPtr<UInv_ItemVM>, TObjectPtr<UInv_SlottedItem>> ItemVMToWidgetMap;

	/** Helper to find SlottedItem by inventory item */
	UInv_SlottedItem* FindSlottedItemForInventoryItem(UInv_InventoryItem* Item) const;
	
	UPROPERTY(EditAnywhere, Category = "Inventory")
	int32 Rows;
	
	UPROPERTY(EditAnywhere, Category = "Inventory")
	int32 Columns;
	
	UPROPERTY(EditAnywhere, Category = "Inventory")
	float TileSize;

	UPROPERTY(EditAnywhere, Category = "Inventory")
	TSubclassOf<UInv_HoverItem> HoverItemClass;

	UPROPERTY()
	TObjectPtr<UInv_HoverItem> HoverItem;

	UPROPERTY(EditAnywhere, Category = "Inventory")
	FVector2D ItemPopUpOffset;

	FInv_TileParameters TileParameters;
	FInv_TileParameters LastTileParameters;
	// Index where an item would be placed if we click on grid at a valid location
	int32 ItemDropIndex {INDEX_NONE};
	FInv_SpaceQuaryResult CurrentQuaryResult;
	bool bMouseWithinCanvas;
	bool bLastMouseWithinCanvas;
	int32 LastHighlightedIndex;
	FIntPoint LastHighlightedDimensions;

	// ============================================
	// Focus Navigation State
	// ============================================

	/** Currently focused slot index for keyboard/gamepad navigation */
	int32 FocusedSlotIndex {INDEX_NONE};

	/** Slot index of the currently open popup (for popup callbacks) */
	int32 PopupSlotIndex {INDEX_NONE};

	/** Calculate target slot index for directional navigation */
	int32 CalculateNavigationTarget(int32 FromIndex, EUINavigation Direction) const;

	/** Set up focus navigation rules between slots */
	void SetupSlotNavigation();
};