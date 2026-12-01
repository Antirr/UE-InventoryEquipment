#pragma once

#include "CoreMinimal.h"
#include "Widgets/Inventory/Slots/Inv_InteractiveSlot.h"
#include "GameplayTagContainer.h"
#include "EquipmentManagement/Inv_EquipmentTypes.h"
#include "Inv_EquipSlot.generated.h"

class UInv_EquipSlotVM;
class UInv_EquipmentComponent;
class UImage;

/**
 * Equipment slot with tag filtering and SlotKey.
 * Used for: armor slots, weapon slots, hotbar slots (with "Inventory.Item.Hotbar" tag).
 *
 * Placement is filtered by SlotTypeTag:
 * - "Equipment.Slot.Armor.Head" - only head armor
 * - "Equipment.Slot.Weapon" - any weapon (parent tag match)
 * - "Inventory.Item.Hotbar" - any item (for hotbar)
 * - "Inventory.Item" - any item
 *
 * SlotKey = SlotTypeTag + SlotIndex for unique identification.
 */
UCLASS()
class INVENTORY_API UInv_EquipSlot : public UInv_InteractiveSlot
{
	GENERATED_BODY()

public:
	// ============================================
	// Slot Identity (SlotKey)
	// ============================================

	/** Get the slot type tag */
	UFUNCTION(BlueprintPure, Category = "EquipSlot")
	FGameplayTag GetSlotTypeTag() const { return SlotTypeTag; }

	/** Get the slot index */
	UFUNCTION(BlueprintPure, Category = "EquipSlot")
	uint8 GetSlotIndex() const { return SlotIndex; }

	/** Get the compound slot key */
	UFUNCTION(BlueprintPure, Category = "EquipSlot")
	FInv_EquipSlotKey GetSlotKey() const { return FInv_EquipSlotKey::Make(SlotTypeTag, SlotIndex); }

	/** Set slot identity at runtime */
	UFUNCTION(BlueprintCallable, Category = "EquipSlot")
	void SetSlotIdentity(const FGameplayTag& InTag, uint8 InIndex);

	// ============================================
	// CanPlace Override (Tag Filtering)
	// ============================================

	/**
	 * Check if item can be placed based on tag matching.
	 * Uses bDirectMatch to determine matching mode:
	 * - true: Item tag must exactly match SlotTypeTag
	 * - false: Item tag must share parent with SlotTypeTag
	 */
	virtual bool CanPlace_Implementation(UInv_ItemVM* ItemVM) const override;

	// ============================================
	// EquipSlotVM Creation (stored in Blueprint)
	// ============================================

	/**
	 * Create EquipSlotVM for the local player.
	 * Gets the local player's EquipmentComponent, creates VM, configures it, and returns it.
	 * Store the returned VM in Blueprint and set up bindings there.
	 * @return The created and configured EquipSlotVM, or nullptr if EquipmentComponent not found
	 */
	UFUNCTION(BlueprintCallable, Category = "EquipSlot")
	UInv_EquipSlotVM* CreateViewModelForLocalPlayer();

	/**
	 * Create EquipSlotVM with a specific EquipmentComponent.
	 * Use this when viewing another player's equipment.
	 * Store the returned VM in Blueprint and set up bindings there.
	 * @param InEquipmentComponent The equipment component to bind to (required)
	 * @return The created and configured EquipSlotVM, or nullptr if component is invalid
	 */
	UFUNCTION(BlueprintCallable, Category = "EquipSlot")
	UInv_EquipSlotVM* CreateViewModel(UInv_EquipmentComponent* InEquipmentComponent);

	/** Called when EquipSlotVM is set - implement in Blueprint for MVVM bindings */
	UFUNCTION(BlueprintImplementableEvent, Category = "EquipSlot")
	void OnEquipSlotViewModelSet(UInv_EquipSlotVM* InViewModel);

	// ============================================
	// Configuration
	// ============================================

	/**
	 * Click behavior for this slot.
	 * - EquipPickedUpItem: Clicking equips the picked up item directly
	 * - OpenFilteredInventory: Clicking opens a filtered inventory popup
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "EquipSlot|Config")
	EInv_EquipSlotClickBehavior ClickBehavior = EInv_EquipSlotClickBehavior::EquipPickedUpItem;

	/**
	 * Use direct tag matching for this slot.
	 * - true (default): Direct match only (Armor.Torso item -> Armor.Torso slot)
	 * - false: Parent match (Weapon.Sword item -> Weapon.Left slot via shared Weapon parent)
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "EquipSlot|Config")
	bool bDirectMatch = true;

	/** Class to use for SlottedItem widget */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "EquipSlot|Config")
	TSubclassOf<UInv_SlottedItem> SlottedItemClass;

	// ============================================
	// Click Processing (with visual sync)
	// ============================================

	/**
	 * Process a slot click through the ViewModel and synchronize visual state.
	 * This is the recommended way to handle clicks - it ensures the widget's
	 * SlottedItem visual stays in sync with the VM's equipped state.
	 *
	 * Call this from Blueprint's click handler instead of directly calling
	 * EquipSlotVM::HandleSlotClicked.
	 *
	 * @param InViewModel The EquipSlotVM stored in Blueprint
	 */
	UFUNCTION(BlueprintCallable, Category = "EquipSlot")
	void ProcessSlotClick(UInv_EquipSlotVM* InViewModel);

	/**
	 * Synchronize the widget's visual state with the ViewModel.
	 * Clears or creates SlottedItem based on VM's IsOccupied state.
	 * Call this after any VM state change if not using ProcessSlotClick.
	 *
	 * @param InViewModel The EquipSlotVM to sync with
	 */
	UFUNCTION(BlueprintCallable, Category = "EquipSlot")
	void SyncVisualWithViewModel(UInv_EquipSlotVM* InViewModel);

	// ============================================
	// Events
	// ============================================

	DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnEquipSlotClicked, UInv_EquipSlot*, Slot, const FGameplayTag&, SlotTypeTag);
	UPROPERTY(BlueprintAssignable, Category = "EquipSlot|Events")
	FOnEquipSlotClicked OnEquipSlotClicked;

	/** Called when the visual should be cleared (item was unequipped via ProcessSlotClick) */
	DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnEquipSlotVisualCleared, UInv_EquipSlot*, Slot);
	UPROPERTY(BlueprintAssignable, Category = "EquipSlot|Events")
	FOnEquipSlotVisualCleared OnEquipSlotVisualCleared;

	/** Called when the visual should be updated (item was equipped via ProcessSlotClick) */
	DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnEquipSlotVisualUpdated, UInv_EquipSlot*, Slot, UInv_ItemVM*, ItemVM);
	UPROPERTY(BlueprintAssignable, Category = "EquipSlot|Events")
	FOnEquipSlotVisualUpdated OnEquipSlotVisualUpdated;

protected:
	// ============================================
	// Bound Widgets (optional)
	// ============================================

	/** Optional icon showing slot type when empty */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UImage> Image_SlotTypeIcon;

	// ============================================
	// Configuration
	// ============================================

	/** Slot type tag for filtering */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "EquipSlot|Config", meta = (Categories = "Equipment,Inventory"))
	FGameplayTag SlotTypeTag;

	/** Slot index for multi-slot support (e.g., hotbar 0-9) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "EquipSlot|Config", meta = (ClampMin = "0", ClampMax = "255"))
	uint8 SlotIndex = 0;

	// ============================================
	// Lifecycle
	// ============================================

	virtual void NativeOnInitialized() override;

	// ============================================
	// UInv_FocusableWidget Overrides
	// ============================================

	virtual void HandleClicked() override;
	virtual void HandleHovered() override;
	virtual void HandleUnhovered() override;
	virtual void HandleContextAction() override;

	// ============================================
	// SlottedItem Override
	// ============================================

	/**
	 * Set a SlottedItem for this equip slot.
	 * Binds to SlottedItem's click event to route clicks through equip slot logic.
	 */
	virtual void SetSlottedItem(UInv_SlottedItem* InSlottedItem) override;

private:
	/** Update slot type icon visibility */
	void UpdateSlotTypeIcon();

	/** Handle SlottedItem click - broadcasts OnEquipSlotClicked for Blueprint to route to VM */
	UFUNCTION()
	void OnSlottedItemClickedHandler(UInv_SlottedItem* SlottedItem);
};
