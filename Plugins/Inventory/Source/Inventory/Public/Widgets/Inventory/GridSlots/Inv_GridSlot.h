#pragma once

#include "CoreMinimal.h"
#include "Widgets/Common/Inv_FocusableWidget.h"
#include "ViewModels/Inv_GridSlotVM.h"
#include "Inv_GridSlot.generated.h"

class UInv_SelectionVM;
class UImage;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnGridSlotFocusEvent, int32, GridIndex);

/**
 * Grid slot widget for inventory display.
 * Thin view layer that forwards all input to SelectionVM.
 *
 * Design:
 * - Widget is purely visual - binds to SlotVM for brush state
 * - All input handling routes through SelectionVM
 * - No item references or state management in widget
 *
 * @deprecated Use UInv_GridSlot from Widgets/Inventory/Slots/ instead
 */
UCLASS()
class INVENTORY_API UInv_GridSlot : public UInv_FocusableWidget
{
	GENERATED_BODY()

public:
	// ============================================
	// Widget Lifecycle
	// ============================================

	virtual void NativeOnInitialized() override;

	// ============================================
	// Slot Properties
	// ============================================

	int32 GetTileIndex() const { return TileIndex; }
	void SetTileIndex(int32 Index) { TileIndex = Index; }

	/** Get slot state from ViewModel */
	EInv_GridSlotState GetGridSlotState() const;

	// ============================================
	// ViewModel Binding
	// ============================================

	/** Bind this slot to a ViewModel */
	UFUNCTION(BlueprintCallable, Category = "GridSlot")
	void BindToViewModel(UInv_GridSlotVM* InViewModel);

	/** Get the bound ViewModel */
	UFUNCTION(BlueprintPure, Category = "GridSlot")
	UInv_GridSlotVM* GetViewModel() const { return BoundViewModel; }

	/** Called when a GridSlotViewModel is assigned. Override in Blueprint to set up bindings. */
	UFUNCTION(BlueprintImplementableEvent, Category = "GridSlot")
	void OnViewModelSet(UInv_GridSlotVM* InViewModel);

	// Focus events for external listeners
	FOnGridSlotFocusEvent OnGridSlotFocused;
	FOnGridSlotFocusEvent OnGridSlotUnfocused;

protected:
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UImage> Image_GridSlot;

	// ============================================
	// UInv_FocusableWidget Overrides
	// ============================================

	virtual void HandleClicked() override;
	virtual void HandleHovered() override;
	virtual void HandleUnhovered() override;
	virtual void HandleFocused() override;
	virtual void HandleUnfocused() override;
	virtual void HandleContextAction() override;

private:
	// Slot index in the grid
	int32 TileIndex = INDEX_NONE;

	/** Bound ViewModel for this slot */
	UPROPERTY()
	TObjectPtr<UInv_GridSlotVM> BoundViewModel;

	/** Cached SelectionVM for routing input */
	UPROPERTY()
	TObjectPtr<UInv_SelectionVM> CachedSelectionVM;

	// Brushes configured in widget, copied to VM on bind
	UPROPERTY(EditAnywhere, Category = "Inventory")
	FSlateBrush Brush_Unoccupied;

	UPROPERTY(EditAnywhere, Category = "Inventory")
	FSlateBrush Brush_Occupied;

	UPROPERTY(EditAnywhere, Category = "Inventory")
	FSlateBrush Brush_Selected;

	UPROPERTY(EditAnywhere, Category = "Inventory")
	FSlateBrush Brush_Invalid;

	/** Get or cache the SelectionVM */
	UInv_SelectionVM* GetSelectionVM();
};
