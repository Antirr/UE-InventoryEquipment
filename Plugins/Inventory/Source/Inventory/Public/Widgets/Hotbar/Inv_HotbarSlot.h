#pragma once

#include "CoreMinimal.h"
#include "Widgets/Common/Inv_FocusableWidget.h"
#include "Inv_HotbarSlot.generated.h"

class UInv_HotbarSlotVM;
class UInv_SelectionVM;
class UImage;
class UTextBlock;

/**
 * Widget for a single hotbar slot.
 * Thin view layer that binds to HotbarSlotVM.
 * Can be used in both HotbarWidget (fixed slots) and CycleableHotbar (cycling display).
 */
UCLASS()
class INVENTORY_API UInv_HotbarSlot : public UInv_FocusableWidget
{
	GENERATED_BODY()

public:
	// ============================================
	// ViewModel Binding
	// ============================================

	/** Bind to a slot ViewModel */
	UFUNCTION(BlueprintCallable, Category = "HotbarSlot")
	void BindToViewModel(UInv_HotbarSlotVM* InViewModel);

	/** Get bound ViewModel */
	UFUNCTION(BlueprintPure, Category = "HotbarSlot")
	UInv_HotbarSlotVM* GetViewModel() const { return BoundViewModel; }

	/** Called when ViewModel is set - implement in Blueprint for MVVM bindings */
	UFUNCTION(BlueprintImplementableEvent, Category = "HotbarSlot")
	void OnViewModelSet(UInv_HotbarSlotVM* InViewModel);

	// ============================================
	// Slot Index (for non-VM scenarios)
	// ============================================

	/** Get the slot index */
	UFUNCTION(BlueprintPure, Category = "HotbarSlot")
	int32 GetSlotIndex() const { return SlotIndex; }

	/** Set the slot index */
	UFUNCTION(BlueprintCallable, Category = "HotbarSlot")
	void SetSlotIndex(int32 Index) { SlotIndex = Index; }

protected:
	// ============================================
	// Bound Widgets (set in Blueprint via BindWidget)
	// ============================================

	/** Background image for the slot */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UImage> Image_Background;

	/** Keybind text (optional, e.g., "1", "2", etc.) */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Text_Keybind;

	/** Selection indicator image (optional) */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UImage> Image_SelectionIndicator;

	// ============================================
	// Read-Only Mode
	// ============================================

	/** Whether this slot is read-only (no drag-drop) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HotbarSlot")
	bool bReadOnly = true;

	// ============================================
	// UInv_FocusableWidget Overrides
	// ============================================

	virtual void HandleClicked() override;
	virtual void HandleHovered() override;
	virtual void HandleUnhovered() override;
	virtual void HandleContextAction() override;

private:
	/** Slot index (0-based) */
	int32 SlotIndex = 0;

	/** Bound ViewModel */
	UPROPERTY()
	TObjectPtr<UInv_HotbarSlotVM> BoundViewModel;

	/** Cached SelectionVM */
	UPROPERTY()
	TObjectPtr<UInv_SelectionVM> CachedSelectionVM;

	/** Get or cache the local SelectionVM */
	UInv_SelectionVM* GetSelectionVM();
};
