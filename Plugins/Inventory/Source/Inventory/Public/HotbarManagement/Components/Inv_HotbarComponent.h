#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "HotbarManagement/Inv_HotbarTypes.h"
#include "Inv_HotbarComponent.generated.h"

class UInv_InventoryComponent;
class UInv_EquipmentComponent;
class UInv_InventoryItem;
class UInv_HotbarVM;

/**
 * Component managing hotbar state and replication.
 * Supports two modes:
 * - Inventory mode: Slots reference InventoryItems directly (Minecraft-style)
 * - Equipment mode: Slots derived from EquipSlots of a type (Elden Ring weapon cycling)
 *
 * The component tracks the currently selected slot and handles cycling.
 * In Equipment mode, changing the selected slot activates/deactivates weapon actors.
 */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent), Blueprintable)
class INVENTORY_API UInv_HotbarComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UInv_HotbarComponent();
	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;

	// ============================================
	// Initialization
	// ============================================

	/**
	 * Initialize the hotbar with the specified number of slots.
	 * For Inventory mode, creates empty slots.
	 * For Equipment mode, creates slots from EquipSlots of EquipmentTypeFilter.
	 */
	UFUNCTION(BlueprintCallable, Category = "Hotbar")
	void InitializeHotbar();

	/** Set reference to inventory component (for Inventory mode) */
	UFUNCTION(BlueprintCallable, Category = "Hotbar")
	void SetInventoryComponent(UInv_InventoryComponent* InInventoryComp);

	/** Set reference to equipment component (for Equipment mode) */
	UFUNCTION(BlueprintCallable, Category = "Hotbar")
	void SetEquipmentComponent(UInv_EquipmentComponent* InEquipmentComp);

	// ============================================
	// Configuration
	// ============================================

	/** The mode this hotbar operates in */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hotbar|Config")
	EInv_HotbarMode HotbarMode = EInv_HotbarMode::Inventory;

	/**
	 * For Equipment mode: The equipment type to filter slots by.
	 * All EquipSlots matching this tag (and its children) will be included.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hotbar|Config",
			  meta = (EditCondition = "HotbarMode == EInv_HotbarMode::Equipment", Categories = "Equipment.Slot"))
	FGameplayTag EquipmentTypeFilter;

	/** Number of slots for Inventory mode */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hotbar|Config",
			  meta = (EditCondition = "HotbarMode == EInv_HotbarMode::Inventory", ClampMin = "1", ClampMax = "10"))
	uint8 SlotCount = 9;

	/** Get the current hotbar mode */
	UFUNCTION(BlueprintPure, Category = "Hotbar|Config")
	EInv_HotbarMode GetHotbarMode() const { return HotbarMode; }

	// ============================================
	// Slot Queries
	// ============================================

	/** Get the number of slots in the hotbar */
	UFUNCTION(BlueprintPure, Category = "Hotbar|Query")
	uint8 GetSlotCount() const { return Slots.Num(); }

	/** Get the slot entry at an index */
	UFUNCTION(BlueprintPure, Category = "Hotbar|Query")
	FInv_HotbarSlotEntry GetSlotEntry(uint8 SlotIndex) const;

	/** Get the item in a specific slot (resolves Equipment mode references) */
	UFUNCTION(BlueprintPure, Category = "Hotbar|Query")
	UInv_InventoryItem* GetItemInSlot(uint8 SlotIndex) const;

	/** Check if a slot is occupied */
	UFUNCTION(BlueprintPure, Category = "Hotbar|Query")
	bool IsSlotOccupied(uint8 SlotIndex) const;

	/** Find which slot an item is in (-1 if not found) */
	UFUNCTION(BlueprintPure, Category = "Hotbar|Query")
	int32 FindSlotForItem(UInv_InventoryItem* Item) const;

	// ============================================
	// Selection State
	// ============================================

	/** Get the currently selected slot index */
	UFUNCTION(BlueprintPure, Category = "Hotbar|Selection")
	uint8 GetSelectedSlotIndex() const { return SelectedSlotIndex; }

	/** Set the selected slot index */
	UFUNCTION(BlueprintCallable, Category = "Hotbar|Selection")
	void SelectSlot(uint8 SlotIndex);

	/** Get the item in the currently selected slot */
	UFUNCTION(BlueprintPure, Category = "Hotbar|Selection")
	UInv_InventoryItem* GetSelectedItem() const;

	// ============================================
	// Cycling
	// ============================================

	/** Cycle to the next slot (wraps around) */
	UFUNCTION(BlueprintCallable, Category = "Hotbar|Cycling")
	void CycleNext();

	/** Cycle to the previous slot (wraps around) */
	UFUNCTION(BlueprintCallable, Category = "Hotbar|Cycling")
	void CyclePrevious();

	// ============================================
	// Slot Assignment (Inventory mode only)
	// ============================================

	/** Assign an item to a hotbar slot (Inventory mode) */
	UFUNCTION(Server, Reliable, Category = "Hotbar|Assignment")
	void Server_AssignItemToSlot(UInv_InventoryItem* Item, uint8 SlotIndex);

	/** Clear a hotbar slot */
	UFUNCTION(Server, Reliable, Category = "Hotbar|Assignment")
	void Server_ClearSlot(uint8 SlotIndex);

	/** Swap two hotbar slots */
	UFUNCTION(Server, Reliable, Category = "Hotbar|Assignment")
	void Server_SwapSlots(uint8 SlotA, uint8 SlotB);

	// ============================================
	// Use Item
	// ============================================

	/** Use the item in the currently selected slot */
	UFUNCTION(BlueprintCallable, Category = "Hotbar|Actions")
	void UseSelectedItem();

	/** Use item in a specific slot */
	UFUNCTION(BlueprintCallable, Category = "Hotbar|Actions")
	void UseItemInSlot(uint8 SlotIndex);

	// ============================================
	// ViewModel
	// ============================================

	/** Get or create the HotbarVM for UI binding */
	UFUNCTION(BlueprintCallable, Category = "Hotbar|ViewModel")
	UInv_HotbarVM* GetHotbarViewModel();

	/** Check if ViewModel exists */
	UFUNCTION(BlueprintPure, Category = "Hotbar|ViewModel")
	bool HasHotbarViewModel() const { return HotbarViewModel != nullptr; }

	// ============================================
	// Delegates
	// ============================================

	/** Called when a slot's contents change */
	UPROPERTY(BlueprintAssignable, Category = "Hotbar|Events")
	FOnHotbarSlotChanged OnSlotChanged;

	/** Called when the selected slot changes */
	UPROPERTY(BlueprintAssignable, Category = "Hotbar|Events")
	FOnHotbarSelectedSlotChanged OnSelectedSlotChanged;

	/** Called when hotbar is cycled (+1 for next, -1 for previous) */
	UPROPERTY(BlueprintAssignable, Category = "Hotbar|Events")
	FOnHotbarCycled OnHotbarCycled;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	// ============================================
	// State (Replicated)
	// ============================================

	/** Array of hotbar slot entries */
	UPROPERTY(Replicated)
	TArray<FInv_HotbarSlotEntry> Slots;

	/** Currently selected slot index */
	UPROPERTY(Replicated)
	uint8 SelectedSlotIndex = 0;

	// ============================================
	// Component References
	// ============================================

	/** Reference to inventory component (for Inventory mode) */
	TWeakObjectPtr<UInv_InventoryComponent> InventoryComponent;

	/** Reference to equipment component (for Equipment mode) */
	TWeakObjectPtr<UInv_EquipmentComponent> EquipmentComponent;

	// ============================================
	// ViewModel
	// ============================================

	/** ViewModel for UI (client-side only) */
	UPROPERTY(Transient)
	TObjectPtr<UInv_HotbarVM> HotbarViewModel;

	/** Create ViewModel if needed */
	void EnsureViewModelCreated();

	/** Destroy ViewModel */
	void DestroyViewModel();

	// ============================================
	// Equipment Mode Helpers
	// ============================================

	/**
	 * For Equipment mode: Activates the selected weapon, deactivates others.
	 * Uses the weapon actor pooling system.
	 */
	void ApplyActiveSlotToEquipment();

	/**
	 * For Equipment mode: Rebuild slots from EquipmentComponent.
	 * Called when equipment changes.
	 */
	void RebuildEquipmentSlots();

	// ============================================
	// Inventory Mode Helpers
	// ============================================

	/** Handle item removed from inventory (clear hotbar slot if affected) */
	UFUNCTION()
	void OnInventoryItemRemoved(UInv_InventoryItem* Item);

	/** Bind to inventory component delegates */
	void BindToInventoryComponent();

	/** Unbind from inventory component delegates */
	void UnbindFromInventoryComponent();

	// ============================================
	// Validation
	// ============================================

	/** Check if slot index is valid */
	bool IsValidSlotIndex(uint8 Index) const { return Index < Slots.Num(); }
};
