#pragma once

#include "CoreMinimal.h"
#include "CommonActivatableWidget.h"
#include "Inv_HotbarWidget.generated.h"

class UInv_HotbarVM;
class UInv_HotbarSlot;
class UPanelWidget;
class UImage;

/**
 * Base hotbar widget - Minecraft-style fixed slots.
 * Shows all slots in a horizontal row with selection indicator that moves.
 *
 * Modes:
 * - bReadOnly = true: HUD display, no mouse editing
 * - bReadOnly = false: Inventory menu editing, can assign items via drag-drop
 *
 * The selection indicator (Image_SelectionFrame) moves over the selected slot.
 * Items remain in fixed slot positions.
 */
UCLASS()
class INVENTORY_API UInv_HotbarWidget : public UCommonActivatableWidget
{
	GENERATED_BODY()

public:
	UInv_HotbarWidget(const FObjectInitializer& ObjectInitializer);

	// ============================================
	// ViewModel Binding
	// ============================================

	/** Set the HotbarVM to bind to */
	UFUNCTION(BlueprintCallable, Category = "Hotbar")
	virtual void SetHotbarViewModel(UInv_HotbarVM* InViewModel);

	/** Get bound ViewModel */
	UFUNCTION(BlueprintPure, Category = "Hotbar")
	UInv_HotbarVM* GetHotbarViewModel() const { return HotbarViewModel; }

	/** Blueprint event when ViewModel is set */
	UFUNCTION(BlueprintImplementableEvent, Category = "Hotbar")
	void OnHotbarViewModelSet(UInv_HotbarVM* InViewModel);

	// ============================================
	// Configuration
	// ============================================

	/** Whether this is a read-only HUD display (true) or editable (false) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hotbar|Config")
	bool bReadOnly = true;

	/** Whether clicking a slot activates/uses the item */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hotbar|Config")
	bool bAllowClickActivation = false;

	/** Class to use for slot widgets */
	UPROPERTY(EditAnywhere, Category = "Hotbar|Config")
	TSubclassOf<UInv_HotbarSlot> SlotWidgetClass;

	/** Slot size in pixels */
	UPROPERTY(EditAnywhere, Category = "Hotbar|Config")
	float SlotSize = 64.f;

	// NOTE: SlotSpacing removed - use the Panel widget's layout settings in Blueprint instead

	// ============================================
	// Slot Access
	// ============================================

	/** Get all slot widgets */
	UFUNCTION(BlueprintPure, Category = "Hotbar")
	TArray<UInv_HotbarSlot*> GetSlotWidgets() const;

	/** Get slot widget at index */
	UFUNCTION(BlueprintPure, Category = "Hotbar")
	UInv_HotbarSlot* GetSlotWidgetAt(int32 Index) const;

protected:
	// ============================================
	// Bound Widgets
	// ============================================

	/** Container for slot widgets (flexible - can be HorizontalBox, VerticalBox, Grid, etc.) */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UPanelWidget> Panel_Content;

	/** Selection frame that moves over selected slot (optional) */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UImage> Image_SelectionFrame;

	// ============================================
	// Lifecycle
	// ============================================

	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;

	// ============================================
	// Slot Management
	// ============================================

	/** Create slot widgets (called after ViewModel is set) */
	virtual void CreateSlotWidgets();

	/** Update selection indicator position */
	virtual void UpdateSelectionIndicator();

	/** Called when selection changes */
	UFUNCTION()
	virtual void OnSelectionChanged(uint8 NewIndex);

	// ============================================
	// State
	// ============================================

	UPROPERTY()
	TObjectPtr<UInv_HotbarVM> HotbarViewModel;

	UPROPERTY()
	TArray<TObjectPtr<UInv_HotbarSlot>> SlotWidgets;
};
