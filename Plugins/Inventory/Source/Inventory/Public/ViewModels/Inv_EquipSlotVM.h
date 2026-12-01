#pragma once

#include "CoreMinimal.h"
#include "ViewModels/Inv_ViewModelBase.h"
#include "GameplayTagContainer.h"
#include "Components/SlateWrapperTypes.h"
#include "Styling/SlateBrush.h"
#include "EquipmentManagement/Inv_EquipmentTypes.h"
#include "Inv_EquipSlotVM.generated.h"

class UInv_ItemVM;
class UTexture2D;
class UInv_EquipmentComponent;

/**
 * ViewModel for an equipment slot (e.g., Helmet, Weapon, Chest).
 *
 * Each slot has a type tag that determines what items can be equipped there.
 * The slot can hold one ItemVM at a time.
 *
 * Click behavior:
 * - If empty: Opens inventory filtered to compatible equipment
 * - If occupied: Can unequip or swap (depending on UI design)
 */
UCLASS(BlueprintType)
class INVENTORY_API UInv_EquipSlotVM : public UInv_ViewModelBase
{
	GENERATED_BODY()

public:
	/** Cleanup delegate bindings when ViewModel is destroyed */
	virtual void Deinitialize() override;

	// ============================================
	// Initialization
	// ============================================

	/**
	 * Setup the equip slot with its type tag and index.
	 * @param InEquipmentTypeTag Tag identifying this slot type (e.g., Inventory.Equipment.Helmet)
	 * @param InSlotIndex Index for multi-slot support (0-255, default 0)
	 * @param InEquipmentComponent Optional reference to the equipment component
	 */
	UFUNCTION(BlueprintCallable, Category = "EquipSlot")
	void SetupSlot(const FGameplayTag& InEquipmentTypeTag, uint8 InSlotIndex = 0,
				   UInv_EquipmentComponent* InEquipmentComponent = nullptr);

	// ============================================
	// Slot Identity
	// ============================================

	/**
	 * The equipment type this slot accepts.
	 * Items must have an EquipmentFragment with matching slot type to be equipped here.
	 */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "EquipSlot|Identity")
	FGameplayTag EquipmentTypeTag;

	/**
	 * Index for multi-slot support (e.g., Elden Ring style 3 right-hand weapon slots).
	 * Combined with EquipmentTypeTag to form a unique slot key.
	 */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "EquipSlot|Identity")
	uint8 SlotIndex = 0;

	/** Display name for this slot (e.g., "Helmet", "Main Hand") */
	UPROPERTY(BlueprintReadWrite, FieldNotify, Category = "EquipSlot|Identity")
	FText SlotDisplayName;

	/**
	 * Click behavior for this slot.
	 * - EquipPickedUpItem: Clicking equips the picked up item directly
	 * - OpenFilteredInventory: Clicking opens a filtered inventory popup (Elden Ring style)
	 */
	UPROPERTY(BlueprintReadWrite, FieldNotify, Category = "EquipSlot|Behavior")
	EInv_EquipSlotClickBehavior ClickBehavior = EInv_EquipSlotClickBehavior::EquipPickedUpItem;

	/**
	 * Use direct tag matching for this slot.
	 * - true (default): Direct match only (Armor.Torso item → Armor.Torso slot)
	 * - false: Parent match only (Weapon.Sword item → Weapon.Left slot via shared Weapon parent)
	 */
	UPROPERTY(BlueprintReadWrite, FieldNotify, Category = "EquipSlot|Behavior")
	bool bDirectMatch = true;

	/**
	 * Get the compound slot key for TMap lookups.
	 * @return FInv_EquipSlotKey combining EquipmentTypeTag and SlotIndex
	 */
	UFUNCTION(BlueprintPure, Category = "EquipSlot|Identity")
	FInv_EquipSlotKey GetSlotKey() const;

	// ============================================
	// Equipped Item State
	// ============================================

	/**
	 * The currently equipped item, or nullptr if slot is empty.
	 */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "EquipSlot|State")
	TObjectPtr<UInv_ItemVM> EquippedItem;

	// ============================================
	// Item Management
	// ============================================

	/**
	 * Equip an item to this slot.
	 * The item must match this slot's equipment type.
	 * @param ItemVM The item to equip
	 * @return True if the item was equipped
	 */
	UFUNCTION(BlueprintCallable, Category = "EquipSlot|Actions")
	bool EquipItem(UInv_ItemVM* ItemVM);

	/**
	 * Unequip the current item from this slot.
	 * @return The unequipped item, or nullptr if slot was empty
	 */
	UFUNCTION(BlueprintCallable, Category = "EquipSlot|Actions")
	UInv_ItemVM* UnequipItem();

	/**
	 * Check if an item can be equipped in this slot.
	 * @param ItemVM The item to check
	 * @return True if the item is compatible with this slot
	 */
	UFUNCTION(BlueprintPure, Category = "EquipSlot|Query")
	bool CanEquipItem(UInv_ItemVM* ItemVM) const;

	// ============================================
	// State Getters (FieldNotify)
	// ============================================

	/** Check if this slot has an equipped item */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "EquipSlot|State")
	bool IsOccupied() const;

	/** Check if this slot is empty */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "EquipSlot|State")
	bool IsEmpty() const;

	// ============================================
	// Component Access
	// ============================================

	/**
	 * Set the equipment component reference.
	 * @param InComponent The equipment component to reference
	 */
	UFUNCTION(BlueprintCallable, Category = "EquipSlot|Component")
	void SetEquipmentComponent(UInv_EquipmentComponent* InComponent);

	/**
	 * Get the equipment component reference.
	 * @return The equipment component, or nullptr if not set
	 */
	UFUNCTION(BlueprintPure, Category = "EquipSlot|Component")
	UInv_EquipmentComponent* GetEquipmentComponent() const;

	/**
	 * Request the server to equip an item to this slot.
	 * Uses the equipment component to send the RPC.
	 * @param ItemVM The item to equip
	 */
	UFUNCTION(BlueprintCallable, Category = "EquipSlot|Actions")
	void RequestEquip(UInv_ItemVM* ItemVM);

	/**
	 * Try to equip the currently picked up item from SelectionVM.
	 * Call this from Blueprint when the equip slot is clicked.
	 * @param WorldContextObject Object to get world context for SelectionVM lookup
	 * @return True if an item was equipped, false if no compatible item was picked up
	 */
	UFUNCTION(BlueprintCallable, Category = "EquipSlot|Actions", meta = (WorldContext = "WorldContextObject"))
	bool TryEquipPickedUpItem(UObject* WorldContextObject);

	/**
	 * Get the currently picked up item if it's compatible with this slot.
	 * Use this for Blueprint bindings: GetCompatiblePickedUpItem -> RequestEquip
	 * @param WorldContextObject Object to get world context for SelectionVM lookup
	 * @return The picked up ItemVM if compatible, nullptr otherwise
	 */
	UFUNCTION(BlueprintPure, Category = "EquipSlot|Query", meta = (WorldContext = "WorldContextObject"))
	UInv_ItemVM* GetCompatiblePickedUpItem(UObject* WorldContextObject) const;

	/**
	 * Handle a slot click. Bind this to the widget's click trigger via MVVM.
	 * Behavior depends on ClickBehavior property:
	 * - EquipPickedUpItem: Equips the picked up item if compatible
	 * - OpenFilteredInventory: Broadcasts OnRequestOpenFilteredInventory
	 * @param WorldContextObject Object to get world context
	 */
	UFUNCTION(BlueprintCallable, Category = "EquipSlot|Actions", meta = (WorldContext = "WorldContextObject"))
	void HandleSlotClicked(UObject* WorldContextObject);

	// ============================================
	// Visual Getters (FieldNotify - for UI binding)
	// ============================================

	/**
	 * Get the empty slot icon from settings (lazy-loaded).
	 * Falls back to DefaultEmptySlotIcon if no specific icon is configured.
	 */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "EquipSlot|Visual")
	UTexture2D* GetEquipIcon() const;

	/**
	 * Get the icon tint from settings.
	 */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "EquipSlot|Visual")
	FLinearColor GetIconTint() const;

	/**
	 * Get the icon to display - equipped item icon or empty slot icon.
	 */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "EquipSlot|Visual")
	UTexture2D* GetDisplayIcon() const;

	/**
	 * Get a brush for the display icon.
	 */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "EquipSlot|Visual")
	FSlateBrush GetDisplayIconBrush() const;

	/**
	 * Get visibility for the equipped item indicator.
	 */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "EquipSlot|Visual")
	ESlateVisibility GetEquippedIndicatorVisibility() const;

	/**
	 * Get visibility for the empty slot indicator.
	 */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "EquipSlot|Visual")
	ESlateVisibility GetEmptySlotVisibility() const;

	/**
	 * Get the equipped item's display name.
	 */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "EquipSlot|Visual")
	FText GetEquippedItemName() const;

	/**
	 * Get the equipped item's rarity color.
	 */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "EquipSlot|Visual")
	FLinearColor GetEquippedItemRarityColor() const;

	// ============================================
	// Events
	// ============================================

	/** Called when an item is equipped to this slot */
	DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnItemEquipped, UInv_EquipSlotVM*, Slot, UInv_ItemVM*, ItemVM);
	UPROPERTY(BlueprintAssignable, Category = "EquipSlot|Events")
	FOnItemEquipped OnItemEquipped;

	/** Called when an item is unequipped from this slot */
	DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnItemUnequipped, UInv_EquipSlotVM*, Slot, UInv_ItemVM*, ItemVM);
	UPROPERTY(BlueprintAssignable, Category = "EquipSlot|Events")
	FOnItemUnequipped OnItemUnequipped;

	/** Called when the slot is clicked (for triggering equip select mode) */
	DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnEquipSlotClicked, UInv_EquipSlotVM*, Slot);
	UPROPERTY(BlueprintAssignable, Category = "EquipSlot|Events")
	FOnEquipSlotClicked OnEquipSlotClicked;

	/**
	 * Called when ClickBehavior is OpenFilteredInventory and slot is clicked.
	 * Blueprint should handle showing the filtered inventory popup.
	 * Pass the EquipmentTypeTag to filter inventory to compatible items.
	 */
	DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnRequestOpenFilteredInventory, UInv_EquipSlotVM*, Slot, const FGameplayTag&, EquipmentTypeTag);
	UPROPERTY(BlueprintAssignable, Category = "EquipSlot|Events")
	FOnRequestOpenFilteredInventory OnRequestOpenFilteredInventory;

private:
	/**
	 * Handle click for EquipPickedUpItem behavior.
	 * Implements the full equip/unequip/swap logic.
	 */
	void HandleEquipPickedUpItemClick(UObject* WorldContextObject);

	// ============================================
	// EquipmentComponent Delegate Handlers
	// ============================================

	/**
	 * Called when EquipmentComponent broadcasts that an item was equipped to a slot.
	 * Filters by SlotKey - only responds if this is OUR slot.
	 */
	UFUNCTION()
	void OnEquipmentSlotEquippedHandler(const FInv_EquipSlotKey& SlotKey, UInv_InventoryItem* Item);

	/**
	 * Called when EquipmentComponent broadcasts that an item was unequipped from a slot.
	 * Filters by SlotKey - only responds if this is OUR slot.
	 */
	UFUNCTION()
	void OnEquipmentSlotUnequippedHandler(const FInv_EquipSlotKey& SlotKey, UInv_InventoryItem* Item);

	/** Flag to prevent handling our own broadcast (when we trigger the equip/unequip) */
	bool bIgnoreNextBroadcast = false;

	/** Weak reference to equipment component */
	TWeakObjectPtr<UInv_EquipmentComponent> EquipmentComponent;

	/** Cached empty slot icon (lazy-loaded from settings) */
	mutable TWeakObjectPtr<UTexture2D> CachedEmptySlotIcon;

	/** Track if we attempted to load the icon */
	mutable bool bEmptyIconLoadAttempted = false;

	/** Helper to broadcast all visual getters after state change */
	void BroadcastVisualChanges();
};
