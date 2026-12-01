#pragma once

#include "CoreMinimal.h"
#include "ViewModels/Inv_ViewModelBase.h"
#include "Inv_HotbarVM.generated.h"

class UInv_HotbarComponent;
class UInv_HotbarSlotVM;
class UInv_InventoryItem;

/**
 * ViewModel for the entire hotbar state.
 * Binds to HotbarComponent and manages HotbarSlotVMs.
 * Used by both HotbarWidget (Minecraft-style) and CycleableHotbar (Elden Ring-style).
 */
UCLASS(BlueprintType)
class INVENTORY_API UInv_HotbarVM : public UInv_ViewModelBase
{
	GENERATED_BODY()

public:
	// ============================================
	// Initialization
	// ============================================

	/** Initialize with hotbar component */
	void InitializeWithComponent(UInv_HotbarComponent* InHotbarComp);

	virtual void Deinitialize() override;

	// ============================================
	// Slot Access
	// ============================================

	/** Array of slot ViewModels */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Hotbar")
	TArray<TObjectPtr<UInv_HotbarSlotVM>> Slots;

	/** Get slot at index */
	UFUNCTION(BlueprintPure, Category = "Hotbar")
	UInv_HotbarSlotVM* GetSlotAt(uint8 Index) const;

	/** Get total slot count */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "Hotbar")
	int32 GetSlotCount() const;

	// ============================================
	// Selection State
	// ============================================

	/** Currently selected slot index */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Hotbar|Selection")
	uint8 SelectedSlotIndex = 0;

	/** Get the selected slot VM */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "Hotbar|Selection")
	UInv_HotbarSlotVM* GetSelectedSlot() const;

	/** Select a slot by index */
	UFUNCTION(BlueprintCallable, Category = "Hotbar|Selection")
	void SelectSlot(uint8 Index);

	// ============================================
	// Cycling (for cycleable widget)
	// ============================================

	/** Cycle to next slot */
	UFUNCTION(BlueprintCallable, Category = "Hotbar|Cycling")
	void CycleNext();

	/** Cycle to previous slot */
	UFUNCTION(BlueprintCallable, Category = "Hotbar|Cycling")
	void CyclePrevious();

	/** Get the slot VM for previous item (wraps around) */
	UFUNCTION(BlueprintPure, Category = "Hotbar|Cycling")
	UInv_HotbarSlotVM* GetPreviousSlot() const;

	/** Get the slot VM for current item */
	UFUNCTION(BlueprintPure, Category = "Hotbar|Cycling")
	UInv_HotbarSlotVM* GetCurrentSlot() const;

	/** Get the slot VM for next item (wraps around) */
	UFUNCTION(BlueprintPure, Category = "Hotbar|Cycling")
	UInv_HotbarSlotVM* GetNextSlot() const;

	// ============================================
	// Actions
	// ============================================

	/** Use item in specified slot */
	UFUNCTION(BlueprintCallable, Category = "Hotbar|Actions")
	void UseSlot(uint8 SlotIndex);

	/** Clear specified slot */
	UFUNCTION(BlueprintCallable, Category = "Hotbar|Actions")
	void ClearSlot(uint8 SlotIndex);

	/** Assign an item to a slot (routes to component Server RPC) */
	UFUNCTION(BlueprintCallable, Category = "Hotbar|Actions")
	void AssignItemToSlot(UInv_InventoryItem* Item, uint8 SlotIndex);

	/** Swap two slots */
	UFUNCTION(BlueprintCallable, Category = "Hotbar|Actions")
	void SwapSlots(uint8 SlotA, uint8 SlotB);

	/** Get the underlying InventoryItem at a slot (for picking up) */
	UFUNCTION(BlueprintPure, Category = "Hotbar|Query")
	UInv_InventoryItem* GetInventoryItemAt(uint8 SlotIndex) const;

	/** Check if hotbar is in Inventory mode (supports item assignment) */
	UFUNCTION(BlueprintPure, Category = "Hotbar|Query")
	bool IsInventoryMode() const;

	// ============================================
	// Events
	// ============================================

	DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSelectionChanged, uint8, NewIndex);
	UPROPERTY(BlueprintAssignable, Category = "Hotbar|Events")
	FOnSelectionChanged OnSelectionChanged;

	DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCycled, int32, Direction);
	UPROPERTY(BlueprintAssignable, Category = "Hotbar|Events")
	FOnCycled OnCycled;

	// ============================================
	// Internal (called by Component)
	// ============================================

	/** Called by component when selected slot changes */
	void OnSelectedSlotChangedInternal(uint8 NewSlotIndex);

	/** Called by component when a slot's contents change */
	void OnSlotChangedInternal(uint8 SlotIndex, UInv_InventoryItem* Item);

private:
	TWeakObjectPtr<UInv_HotbarComponent> HotbarComponent;

	/** Create slot ViewModels */
	void CreateSlotViewModels();

	/** Destroy slot ViewModels */
	void DestroySlotViewModels();

	/** Bind to component delegates */
	void BindToComponent();

	/** Unbind from component delegates */
	void UnbindFromComponent();

	/** Update selection state on all slots */
	void UpdateSlotSelectionStates();

	/** Refresh slot data from component */
	void RefreshSlotData(uint8 SlotIndex);

	/** Component delegate handlers */
	UFUNCTION()
	void HandleSlotChanged(uint8 SlotIndex, UInv_InventoryItem* Item);

	UFUNCTION()
	void HandleSelectedSlotChanged(uint8 NewSlotIndex);

	UFUNCTION()
	void HandleCycled(int32 Direction);
};
