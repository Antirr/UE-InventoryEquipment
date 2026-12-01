#pragma once

#include "CoreMinimal.h"
#include "Widgets/Common/Inv_FocusableWidget.h"
#include "Inv_Slot.generated.h"

class USizeBox;
class UOverlay;
class UNamedSlot;
class UImage;

/**
 * Base slot widget - minimal structural container.
 * Provides: SizeBox, Overlay with NamedSlot for content, Selection image.
 *
 * Designed for maximum efficiency with hundreds of slots.
 * Contains NO gameplay logic - just structure and size configuration.
 *
 * Inheritance:
 * - UInv_DisplaySlot: Adds tag binding for display-only slots (HUD)
 * - UInv_GridSlot: Adds CanPlace logic for interactive inventory slots
 */
UCLASS()
class INVENTORY_API UInv_Slot : public UInv_FocusableWidget
{
	GENERATED_BODY()

public:
	UInv_Slot(const FObjectInitializer& ObjectInitializer);

	// ============================================
	// Size Configuration
	// ============================================

	/** Set the slot size in pixels */
	UFUNCTION(BlueprintCallable, Category = "Slot")
	void SetSlotSize(float Size);

	/** Get the current slot size */
	UFUNCTION(BlueprintPure, Category = "Slot")
	float GetSlotSize() const { return SlotSize; }

	// ============================================
	// Selection Visual
	// ============================================

	/** Show or hide the selection indicator */
	UFUNCTION(BlueprintCallable, Category = "Slot")
	void SetSelectionVisible(bool bVisible);

	/** Check if selection is visible */
	UFUNCTION(BlueprintPure, Category = "Slot")
	bool IsSelectionVisible() const;

	// ============================================
	// Content Access
	// ============================================

	/** Get the NamedSlot for adding content (SlottedItem) */
	UFUNCTION(BlueprintPure, Category = "Slot")
	UNamedSlot* GetContentSlot() const { return NamedSlot_Content; }

	/** Get the overlay root for manual child management */
	UFUNCTION(BlueprintPure, Category = "Slot")
	UOverlay* GetOverlayRoot() const { return Overlay_Root; }

protected:
	// ============================================
	// Bound Widgets
	// ============================================

	/** Root size box for slot dimensions */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<USizeBox> SizeBox_Root;

	/** Overlay for layering content and selection */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UOverlay> Overlay_Root;

	/** Named slot for content widget (SlottedItem) */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UNamedSlot> NamedSlot_Content;

	/** Selection indicator image (top layer) */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UImage> Image_Selection;

	// ============================================
	// Configuration
	// ============================================

	/** Slot size in pixels */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slot|Config", meta = (ClampMin = "16.0"))
	float SlotSize = 64.f;

	// ============================================
	// Lifecycle
	// ============================================

	virtual void NativePreConstruct() override;
	virtual void NativeOnInitialized() override;

	/** Apply size to SizeBox */
	void ApplySlotSize();
};
