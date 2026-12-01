#pragma once

#include "CoreMinimal.h"
#include "ViewModels/Inv_ViewModelBase.h"
#include "GameplayTagContainer.h"
#include "Inv_SelectionVM.generated.h"

class UInv_ItemVM;
class UInv_ItemContainerVM;
class UInv_GridSlotVM;
class APlayerState;

/**
 * Represents another player's selection in a shared container.
 */
USTRUCT(BlueprintType)
struct INVENTORY_API FInv_RemoteSelection
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly)
	TWeakObjectPtr<APlayerState> Player;

	UPROPERTY(BlueprintReadOnly)
	TWeakObjectPtr<UInv_ItemVM> SelectedItem;

	UPROPERTY(BlueprintReadOnly)
	TWeakObjectPtr<UInv_GridSlotVM> SelectedSlot;

	/** Player's display color for their selection highlight */
	UPROPERTY(BlueprintReadOnly)
	FLinearColor SelectionColor = FLinearColor::White;
};

/**
 * ViewModel for managing the current selection state in the inventory UI.
 * Tracks the active container (for category tabs), selected item, and hovered slot.
 *
 * Selection logic:
 * - When an item is selected, its container becomes active (if not already)
 * - When a container becomes active, its first item is auto-selected
 * - HoveredSlot tracks mouse/gamepad focus for placement preview
 *
 * Multiplayer support:
 * - Each local player has their own SelectionVM
 * - For shared containers (chests), tracks other players' selections
 * - Widgets can check if items are selected by local or remote players
 */
UCLASS(BlueprintType)
class INVENTORY_API UInv_SelectionVM : public UInv_ViewModelBase
{
	GENERATED_BODY()

public:
	// ============================================
	// Local Selection State (FieldNotify for UI binding)
	// ============================================

	/**
	 * Currently active container (for category tabs).
	 * The grid widget binds to this container to display its slots.
	 */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Selection")
	TObjectPtr<UInv_ItemContainerVM> ActiveContainer;

	/**
	 * Currently selected/focused item (for context menu, description panel).
	 * Set by both mouse hover and keyboard navigation.
	 */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Selection")
	TObjectPtr<UInv_ItemVM> SelectedItem;

	/**
	 * Currently hovered slot (for placement preview when dragging).
	 */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Selection")
	TObjectPtr<UInv_GridSlotVM> HoveredSlot;

	/**
	 * Origin slot index of the currently hovered item.
	 * Used for multi-slot item highlighting.
	 */
	UPROPERTY(BlueprintReadOnly, Category = "Selection")
	int32 HoveredOriginSlotIndex = INDEX_NONE;

	// ============================================
	// Drag State (PickedUp Item)
	// ============================================

	/**
	 * Currently picked up / dragged item (follows cursor).
	 * The source slot widget manages its own visual state.
	 */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Selection|Drag")
	TObjectPtr<UInv_ItemVM> PickedUpItem;


	// ============================================
	// Multiplayer: Other Players' Selections
	// ============================================

	/**
	 * Other players' selections in the currently active shared container.
	 * Only populated when viewing a shared container (chest, trade window, etc.)
	 */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Selection|Multiplayer")
	TArray<FInv_RemoteSelection> RemoteSelections;

	/**
	 * Whether the current active container is shared (visible to other players).
	 * When true, selection changes should be broadcast to other viewers.
	 */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Selection|Multiplayer")
	bool bIsViewingSharedContainer = false;

	// ============================================
	// Local Selection Commands
	// ============================================

	/**
	 * Set the active container.
	 * If the container is different from the current active one,
	 * the first item in that container will be automatically selected.
	 * If the container has no items, the selected item will be cleared.
	 *
	 * @param Container The container to make active
	 * @param bIsShared Whether this container is shared with other players
	 */
	UFUNCTION(BlueprintCallable, Category = "Selection")
	void SetActiveContainer(UInv_ItemContainerVM* Container, bool bIsShared = false);

	/**
	 * Set the selected item.
	 * If the item is in a different container than the active one,
	 * the active container will be updated to match.
	 *
	 * @param ItemVM The item to select (can be nullptr to clear selection)
	 */
	UFUNCTION(BlueprintCallable, Category = "Selection")
	void SetSelectedItem(UInv_ItemVM* ItemVM);

	/**
	 * Set the hovered slot by origin index.
	 * Handles multi-slot item highlighting via ActiveContainer.
	 * Call with INDEX_NONE to clear hover state.
	 *
	 * @param OriginSlotIndex The origin slot index of the item being hovered
	 */
	UFUNCTION(BlueprintCallable, Category = "Selection")
	void SetHoveredSlotByOrigin(int32 OriginSlotIndex);

	/**
	 * Set the hovered slot (legacy, extracts origin from slot).
	 *
	 * @param Slot The slot being hovered (can be nullptr to clear)
	 */
	UFUNCTION(BlueprintCallable, Category = "Selection")
	void SetHoveredSlot(UInv_GridSlotVM* Slot);

	/**
	 * Clear the current selection (item and hovered slot, but keeps active container).
	 */
	UFUNCTION(BlueprintCallable, Category = "Selection")
	void ClearSelection();

	/**
	 * Clear everything including the active container.
	 */
	UFUNCTION(BlueprintCallable, Category = "Selection")
	void ClearAll();

	// ============================================
	// Picked Up Item (Drag State)
	// ============================================

	/**
	 * Set the picked up item (starts dragging).
	 * The slot widget is responsible for clearing its own visual before calling this.
	 * Broadcasts OnItemPickedUp for UI to create cursor-following HoverItem widget.
	 *
	 * @param ItemVM The item to pick up
	 */
	UFUNCTION(BlueprintCallable, Category = "Selection|Drag")
	void SetPickedUpItem(UInv_ItemVM* ItemVM);

	/**
	 * Clear the picked up item state.
	 * Broadcasts OnPickUpCancelled so source widgets can restore their visual if needed.
	 */
	UFUNCTION(BlueprintCallable, Category = "Selection|Drag")
	void ClearPickedUpItem();

	/** Check if there's currently a picked up item */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "Selection|Drag")
	bool HasPickedUpItem() const;

	// ============================================
	// Multiplayer Selection Commands
	// ============================================

	/**
	 * Called by replication system when another player's selection changes.
	 * Updates RemoteSelections array.
	 *
	 * @param Player The remote player whose selection changed
	 * @param SelectedItemVM The item they selected (nullptr if cleared)
	 * @param SelectedSlotVM The slot they selected
	 * @param PlayerColor The player's highlight color
	 */
	UFUNCTION(BlueprintCallable, Category = "Selection|Multiplayer")
	void OnRemotePlayerSelectionChanged(APlayerState* Player, UInv_ItemVM* SelectedItemVM, UInv_GridSlotVM* SelectedSlotVM, FLinearColor PlayerColor);

	/**
	 * Called when a remote player stops viewing the shared container.
	 */
	UFUNCTION(BlueprintCallable, Category = "Selection|Multiplayer")
	void OnRemotePlayerLeftContainer(APlayerState* Player);

	/**
	 * Clear all remote player selections (when leaving a shared container).
	 */
	UFUNCTION(BlueprintCallable, Category = "Selection|Multiplayer")
	void ClearRemoteSelections();

	// ============================================
	// Selection Queries
	// ============================================

	/** Check if an item is currently selected by the local player */
	UFUNCTION(BlueprintPure, Category = "Selection|Query")
	bool IsSelectedByLocalPlayer(UInv_ItemVM* ItemVM) const;

	/** Check if an item is currently selected by any remote player */
	UFUNCTION(BlueprintPure, Category = "Selection|Query")
	bool IsSelectedByRemotePlayer(UInv_ItemVM* ItemVM) const;

	/** Check if an item is selected by anyone (local or remote) */
	UFUNCTION(BlueprintPure, Category = "Selection|Query")
	bool IsSelectedByAnyPlayer(UInv_ItemVM* ItemVM) const;

	/** Get the remote player selecting an item (returns nullptr if not selected by remote) */
	UFUNCTION(BlueprintPure, Category = "Selection|Query")
	APlayerState* GetRemotePlayerSelectingItem(UInv_ItemVM* ItemVM) const;

	/** Get the selection color for an item (local player color, remote player color, or invalid if not selected) */
	UFUNCTION(BlueprintPure, Category = "Selection|Query")
	FLinearColor GetSelectionColorForItem(UInv_ItemVM* ItemVM) const;

	/** Check if a slot is hovered by the local player */
	UFUNCTION(BlueprintPure, Category = "Selection|Query")
	bool IsSlotHoveredByLocalPlayer(UInv_GridSlotVM* SlotVM) const;

	/** Check if a slot is selected by any remote player */
	UFUNCTION(BlueprintPure, Category = "Selection|Query")
	bool IsSlotSelectedByRemotePlayer(UInv_GridSlotVM* SlotVM) const;

	// ============================================
	// FieldNotify Getters
	// ============================================

	/** Check if an item is currently selected */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "Selection|State")
	bool HasSelectedItem() const;

	/** Check if a container is currently active */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "Selection|State")
	bool HasActiveContainer() const;

	/** Check if a slot is currently being hovered */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "Selection|State")
	bool HasHoveredSlot() const;

	/** Check if any remote players have selections */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "Selection|State")
	bool HasRemoteSelections() const;

	/** Get visibility for selection-dependent UI elements */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "Selection|Visual")
	ESlateVisibility GetSelectionVisibility() const;

	// ============================================
	// Delegates for Replication
	// ============================================

	/** Called when local selection changes - shared containers should broadcast this */
	DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnLocalSelectionChanged, UInv_ItemVM*, SelectedItem, UInv_GridSlotVM*, SelectedSlot);
	UPROPERTY(BlueprintAssignable, Category = "Selection|Events")
	FOnLocalSelectionChanged OnLocalSelectionChanged;

	// ============================================
	// Drag Events (for UI to create/destroy HoverItem widget)
	// ============================================

	/** Called when an item is picked up - UI should create cursor-following HoverItem widget */
	DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnItemPickedUp, UInv_ItemVM*, ItemVM);
	UPROPERTY(BlueprintAssignable, Category = "Selection|Events")
	FOnItemPickedUp OnItemPickedUp;

	/** Called when picked up item is cleared - UI should destroy HoverItem widget */
	DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPickedUpItemCleared, UInv_ItemVM*, ItemVM);
	UPROPERTY(BlueprintAssignable, Category = "Selection|Events")
	FOnPickedUpItemCleared OnPickedUpItemCleared;

	/** Local player's selection color (for shared container highlights) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Selection|Visual")
	FLinearColor LocalPlayerSelectionColor = FLinearColor(0.2f, 0.6f, 1.0f, 1.0f); // Blue
};
