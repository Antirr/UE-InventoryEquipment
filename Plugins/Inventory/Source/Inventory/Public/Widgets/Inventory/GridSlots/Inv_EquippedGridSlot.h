// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Inv_GridSlot.h"
#include "GameplayTagContainer.h"
#include "EquipmentManagement/Inv_EquipmentTypes.h"

#include "Inv_EquippedGridSlot.generated.h"

class UOverlay;
class UInv_SlottedItem;
class UInv_EquipSlotVM;
class UInv_EquipmentComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnEquippedGridSlotClicked, UInv_EquippedGridSlot*, EquippedSlot,
                                             const FGameplayTag&, EquipmentTypeTag);

/**
 * @deprecated Use UInv_EquipSlot from Widgets/Inventory/Slots/ instead
 */
UCLASS()
class INVENTORY_API UInv_EquippedGridSlot : public UInv_GridSlot
{
	GENERATED_BODY()

public:
	UInv_SlottedItem* OnItemEquipped(UInv_InventoryItem* Item, const FGameplayTag& EquipmentTag, float TileSize);
	void SetEquippedSlottedItem(UInv_SlottedItem* Item) { EquippedSlottedItem = Item; }
	UInv_SlottedItem* GetEquippedSlottedItem() const { return EquippedSlottedItem; }

	/** Get the inventory item currently equipped in this slot (via EquippedSlottedItem) */
	UFUNCTION(BlueprintPure, Category = "EquippedSlot")
	UInv_InventoryItem* GetEquippedInventoryItem() const;

	/** Check if this slot has an equipped item */
	UFUNCTION(BlueprintPure, Category = "EquippedSlot")
	bool HasEquippedItem() const { return EquippedSlottedItem != nullptr; }

	/** Get the equipment type tag this slot accepts */
	FGameplayTag GetEquipmentTypeTag() const { return EquipmentTypeTag; }

	/** Get the slot index for multi-slot support */
	UFUNCTION(BlueprintPure, Category = "EquippedSlot")
	uint8 GetSlotIndex() const { return SlotIndex; }

	/**
	 * Get the compound slot key for this slot.
	 * @return FInv_EquipSlotKey combining EquipmentTypeTag and SlotIndex
	 */
	UFUNCTION(BlueprintPure, Category = "EquippedSlot")
	FInv_EquipSlotKey GetSlotKey() const { return FInv_EquipSlotKey::Make(EquipmentTypeTag, SlotIndex); }

	/**
	 * Create EquipSlotVM for the local player.
	 * Gets the local player's EquipmentComponent, creates VM, configures it, and returns it.
	 * Use this for the player's own equipment UI.
	 * Also updates the EquippedSlottedItem if one exists.
	 * @return The created and configured EquipSlotVM, or nullptr if EquipmentComponent not found
	 */
	UFUNCTION(BlueprintCallable, Category = "EquippedSlot")
	UInv_EquipSlotVM* CreateViewModelForLocalPlayer();

	/**
	 * Create EquipSlotVM with a specific EquipmentComponent.
	 * Use this when viewing another player's equipment.
	 * Also updates the EquippedSlottedItem if one exists.
	 * @param InEquipmentComponent The equipment component to bind to (required)
	 * @return The created and configured EquipSlotVM, or nullptr if component is invalid
	 */
	UFUNCTION(BlueprintCallable, Category = "EquippedSlot")
	UInv_EquipSlotVM* CreateViewModel(UInv_EquipmentComponent* InEquipmentComponent);

	/**
	 * Called when this slot is clicked.
	 * Implement in Blueprint to call EquipSlotVM->HandleSlotClicked().
	 */
	UFUNCTION(BlueprintImplementableEvent, Category = "EquippedSlot")
	void NotifySlotClicked();

	/** Broadcast when this equip slot is clicked (for external listeners like SpatialInventory). */
	UPROPERTY(BlueprintAssignable, Category = "EquippedSlot|Events")
	FOnEquippedGridSlotClicked OnEquippedSlotClicked;

protected:
	// ============================================
	// UInv_FocusableWidget Overrides
	// ============================================

	virtual void HandleClicked() override;
	virtual void HandleHovered() override;
	virtual void HandleUnhovered() override;
	virtual void HandleContextAction() override;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UImage> Image_EquipmentType;

private:
	/** The equipment type this slot accepts */
	UPROPERTY(EditAnywhere, Category = "Inventory")
	FGameplayTag EquipmentTypeTag;

	/**
	 * Slot index for multi-slot support (e.g., Elden Ring style 3 weapon slots).
	 * Designer sets this per slot to differentiate between slots of the same type.
	 * Default is 0 for single-slot equipment types.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory", meta = (ClampMin = "0", ClampMax = "255", AllowPrivateAccess = "true"))
	uint8 SlotIndex = 0;

	/**
	 * Click behavior for this slot. Passed to EquipSlotVM when created.
	 * - EquipPickedUpItem: Clicking equips the picked up item directly
	 * - OpenFilteredInventory: Clicking opens a filtered inventory popup (Elden Ring style)
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory", meta = (AllowPrivateAccess = "true"))
	EInv_EquipSlotClickBehavior ClickBehavior = EInv_EquipSlotClickBehavior::EquipPickedUpItem;

	/**
	 * Use direct tag matching for this slot.
	 * - true (default): Direct match only (Armor.Torso item → Armor.Torso slot)
	 * - false: Parent match only (Weapon.Sword item → Weapon.Left slot via shared Weapon parent)
	 * Set to false for weapon Left/Right slots where any weapon type can be equipped.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory", meta = (AllowPrivateAccess = "true"))
	bool bDirectMatch = true;

	UPROPERTY(EditAnywhere, Category = "Inventory")
	TSubclassOf<UInv_SlottedItem> SlottedItemClass;

	UPROPERTY()
	TObjectPtr<UInv_SlottedItem> EquippedSlottedItem;

	UPROPERTY(meta=(BindWidgetOptional))
	TObjectPtr<UOverlay> Overlay_Root;
};
