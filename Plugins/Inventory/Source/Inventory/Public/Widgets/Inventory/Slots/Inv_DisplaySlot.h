#pragma once

#include "CoreMinimal.h"
#include "Widgets/Inventory/Slots/Inv_Slot.h"
#include "GameplayTagContainer.h"
#include "Inv_DisplaySlot.generated.h"

class UInv_EquipSlotVM;
class UInv_SlottedItem;
class UTextBlock;

/**
 * Display-only slot widget for HUD hotbar.
 * Shows item from a specific EquipSlot without interaction.
 *
 * Usage:
 * - Set EquipSlotTag to the equipment slot to display (e.g., "Inventory.Item.Hotbar")
 * - Set SlotIndex for the specific slot (0-9)
 * - Widget binds to EquipSlotVM and displays the equipped item
 *
 * No placement logic - purely for display.
 * For interactive slots, use UInv_GridSlot or UInv_EquipSlot.
 */
UCLASS()
class INVENTORY_API UInv_DisplaySlot : public UInv_Slot
{
	GENERATED_BODY()

public:
	// ============================================
	// Slot Identity
	// ============================================

	/** Get the equipment slot tag this display shows */
	UFUNCTION(BlueprintPure, Category = "DisplaySlot")
	FGameplayTag GetEquipSlotTag() const { return EquipSlotTag; }

	/** Get the slot index */
	UFUNCTION(BlueprintPure, Category = "DisplaySlot")
	uint8 GetSlotIndex() const { return SlotIndex; }

	/** Set slot identity at runtime */
	UFUNCTION(BlueprintCallable, Category = "DisplaySlot")
	void SetSlotIdentity(const FGameplayTag& InTag, uint8 InIndex);

	// ============================================
	// ViewModel Support (stored in Blueprint)
	// ============================================

	/** Called when ViewModel is set - implement in Blueprint for MVVM bindings */
	UFUNCTION(BlueprintImplementableEvent, Category = "DisplaySlot")
	void OnViewModelSet(UInv_EquipSlotVM* InViewModel);

	// ============================================
	// Content Management
	// ============================================

	/** Get the SlottedItem widget displaying the content */
	UFUNCTION(BlueprintPure, Category = "DisplaySlot")
	UInv_SlottedItem* GetSlottedItem() const { return SlottedItemWidget; }

	/** Class to use for SlottedItem widget */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DisplaySlot|Config")
	TSubclassOf<UInv_SlottedItem> SlottedItemClass;

	// ============================================
	// Display Configuration
	// ============================================

	/** Whether to show keybind text (e.g., "1", "2") */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DisplaySlot|Config")
	bool bShowKeybind = true;

	/** Whether items can be clicked (for activation) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DisplaySlot|Config")
	bool bAllowItemInteraction = false;

protected:
	// ============================================
	// Bound Widgets (optional)
	// ============================================

	/** Keybind text display (e.g., "1", "2", etc.) */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Text_Keybind;

	// ============================================
	// Configuration
	// ============================================

	/** Equipment slot tag to display */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DisplaySlot|Config", meta = (Categories = "Equipment,Inventory"))
	FGameplayTag EquipSlotTag;

	/** Slot index for multi-slot support */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DisplaySlot|Config", meta = (ClampMin = "0", ClampMax = "255"))
	uint8 SlotIndex = 0;

	// ============================================
	// Lifecycle
	// ============================================

	virtual void NativeOnInitialized() override;

	// ============================================
	// UInv_FocusableWidget Overrides
	// ============================================

	/** Display slots don't handle clicks directly */
	virtual void HandleClicked() override;
	virtual void HandleHovered() override;
	virtual void HandleUnhovered() override;

private:
	/** Created SlottedItem widget (set via Blueprint or C++) */
	UPROPERTY()
	TObjectPtr<UInv_SlottedItem> SlottedItemWidget;

	/** Update keybind text display */
	void UpdateKeybindText();
};
