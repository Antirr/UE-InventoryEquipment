#pragma once

#include "CoreMinimal.h"
#include "Widgets/Hotbar/Inv_HotbarWidget.h"
#include "Inv_CycleableHotbar.generated.h"

/**
 * Cycleable hotbar widget - Elden Ring-style.
 * Shows 1-3 visible "display slots" that cycle through when scrolling.
 *
 * Features:
 * - Configurable visible slot count (1-3)
 * - Current item centered (with optional previous/next preview)
 * - Items visually cycle instead of selection indicator moving
 * - Can reference EquipSlots for weapon cycling
 *
 * Layout (with 3 visible slots):
 * [Previous] [Current] [Next]
 *    0.7x      1.0x     0.7x
 */
UCLASS()
class INVENTORY_API UInv_CycleableHotbar : public UInv_HotbarWidget
{
	GENERATED_BODY()

public:
	UInv_CycleableHotbar(const FObjectInitializer& ObjectInitializer);

	// ============================================
	// Configuration
	// ============================================

	/** Number of visible slots (1 = just current, 2 = current + next, 3 = prev/current/next) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CycleableHotbar|Config",
			  meta = (ClampMin = "1", ClampMax = "3"))
	int32 VisibleSlotCount = 3;

	/** Show previous item preview */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CycleableHotbar|Config")
	bool bShowPreviousItem = true;

	/** Show next item preview */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CycleableHotbar|Config")
	bool bShowNextItem = true;

	/** Scale for prev/next slots (smaller than current) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CycleableHotbar|Config")
	float PreviewSlotScale = 0.7f;

	// ============================================
	// Cycling Actions
	// ============================================

	/** Cycle to next item */
	UFUNCTION(BlueprintCallable, Category = "CycleableHotbar|Actions")
	void CycleNext();

	/** Cycle to previous item */
	UFUNCTION(BlueprintCallable, Category = "CycleableHotbar|Actions")
	void CyclePrevious();

	// ============================================
	// Display Slot Access
	// ============================================

	/** Get the slot VM for previous item (wraps around) */
	UFUNCTION(BlueprintPure, Category = "CycleableHotbar|Display")
	UInv_HotbarSlotVM* GetPreviousSlotVM() const;

	/** Get the slot VM for current item */
	UFUNCTION(BlueprintPure, Category = "CycleableHotbar|Display")
	UInv_HotbarSlotVM* GetCurrentSlotVM() const;

	/** Get the slot VM for next item (wraps around) */
	UFUNCTION(BlueprintPure, Category = "CycleableHotbar|Display")
	UInv_HotbarSlotVM* GetNextSlotVM() const;

protected:
	// ============================================
	// Fixed Display Slots (bound in Blueprint)
	// ============================================

	/** Previous item slot (optional) */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UInv_HotbarSlot> Slot_Prev;

	/** Current/selected item slot */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UInv_HotbarSlot> Slot_Current;

	/** Next item slot (optional) */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UInv_HotbarSlot> Slot_Next;

	// ============================================
	// Overrides
	// ============================================

	/** Override to bind prev/current/next instead of creating slots dynamically */
	virtual void CreateSlotWidgets() override;

	/** Override - no moving indicator, items cycle instead */
	virtual void UpdateSelectionIndicator() override;

	/** Override to rebind display slots */
	virtual void OnSelectionChanged(uint8 NewIndex) override;

private:
	/** Update which slot VMs are bound to the display slots */
	void UpdateVisibleSlots();

	/** Handle cycle events */
	UFUNCTION()
	void OnCycled(int32 Direction);
};
