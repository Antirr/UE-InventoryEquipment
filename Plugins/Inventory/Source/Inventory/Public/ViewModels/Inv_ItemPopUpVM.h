#pragma once

#include "CoreMinimal.h"
#include "ViewModels/Inv_ViewModelBase.h"
#include "Components/SlateWrapperTypes.h"
#include "Inv_ItemPopUpVM.generated.h"

class UInv_ItemVM;
class UInv_SelectionVM;

/**
 * ViewModel for the item context popup menu.
 * Determines button visibility and text based on the target item's fragments.
 *
 * Primary action priority:
 * 1. Equipment (Equip/Unequip) - if item has EquipmentFragment
 * 2. Consumable (Use/Consume) - if item has ConsumableFragment
 *
 * Other actions:
 * - Drop: Always available
 * - Split: Available if stackable and StackCount > 1
 */
UCLASS(BlueprintType)
class INVENTORY_API UInv_ItemPopUpVM : public UInv_ViewModelBase
{
	GENERATED_BODY()

public:
	// ============================================
	// Setup
	// ============================================

	/**
	 * Initialize the popup VM with a target item.
	 * Call this when opening the popup for an item.
	 * @param InItemVM The item to show actions for
	 * @param InSelectionVM Optional SelectionVM for executing actions
	 */
	UFUNCTION(BlueprintCallable, Category = "ItemPopUp")
	void SetTargetItem(UInv_ItemVM* InItemVM, UInv_SelectionVM* InSelectionVM = nullptr);

	/** Get the target item */
	UFUNCTION(BlueprintPure, Category = "ItemPopUp")
	UInv_ItemVM* GetTargetItem() const { return TargetItem; }

	// ============================================
	// Primary Action (Equip/Unequip or Consume)
	// ============================================

	/** Get the text for the primary action button */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "ItemPopUp|Primary")
	FText GetPrimaryActionText() const;

	/** Get visibility for the primary action button */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "ItemPopUp|Primary")
	ESlateVisibility GetPrimaryActionVisibility() const;

	/** Check if primary action is Equip/Unequip (vs Consume) */
	UFUNCTION(BlueprintPure, Category = "ItemPopUp|Primary")
	bool IsPrimaryActionEquipment() const;

	/** Execute the primary action (Equip/Unequip or Consume) */
	UFUNCTION(BlueprintCallable, Category = "ItemPopUp|Primary")
	void ExecutePrimaryAction();

	// ============================================
	// Drop Action
	// ============================================

	/** Get visibility for the drop button (always visible) */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "ItemPopUp|Drop")
	ESlateVisibility GetDropVisibility() const;

	/** Execute drop action */
	UFUNCTION(BlueprintCallable, Category = "ItemPopUp|Drop")
	void ExecuteDropAction();

	// ============================================
	// Split Action
	// ============================================

	/** Get visibility for the split button/slider */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "ItemPopUp|Split")
	ESlateVisibility GetSplitVisibility() const;

	/** Get the maximum split amount (StackCount - 1) */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "ItemPopUp|Split")
	int32 GetMaxSplitAmount() const;

	/** Get the minimum split amount (always 1) */
	UFUNCTION(BlueprintPure, Category = "ItemPopUp|Split")
	int32 GetMinSplitAmount() const { return 1; }

	/** Current split amount (for slider binding) */
	UPROPERTY(BlueprintReadWrite, FieldNotify, Category = "ItemPopUp|Split")
	int32 SplitAmount = 1;

	/** Execute split action with current SplitAmount */
	UFUNCTION(BlueprintCallable, Category = "ItemPopUp|Split")
	void ExecuteSplitAction();

	// ============================================
	// Events
	// ============================================

	/** Called when any action is executed - popup should close */
	DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnActionExecuted);
	UPROPERTY(BlueprintAssignable, Category = "ItemPopUp|Events")
	FOnActionExecuted OnActionExecuted;

	/** Called when equip/unequip action is executed */
	DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnEquipAction, UInv_ItemVM*, ItemVM, bool, bEquipped);
	UPROPERTY(BlueprintAssignable, Category = "ItemPopUp|Events")
	FOnEquipAction OnEquipAction;

	/** Called when consume action is executed */
	DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnConsumeAction, UInv_ItemVM*, ItemVM);
	UPROPERTY(BlueprintAssignable, Category = "ItemPopUp|Events")
	FOnConsumeAction OnConsumeAction;

	/** Called when drop action is executed */
	DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnDropAction, UInv_ItemVM*, ItemVM);
	UPROPERTY(BlueprintAssignable, Category = "ItemPopUp|Events")
	FOnDropAction OnDropAction;

	/** Called when split action is executed */
	DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnSplitAction, UInv_ItemVM*, ItemVM, int32, SplitAmount);
	UPROPERTY(BlueprintAssignable, Category = "ItemPopUp|Events")
	FOnSplitAction OnSplitAction;

private:
	/** The item this popup is showing actions for */
	UPROPERTY()
	TObjectPtr<UInv_ItemVM> TargetItem;

	/** Reference to SelectionVM for coordinating actions */
	UPROPERTY()
	TWeakObjectPtr<UInv_SelectionVM> SelectionVM;
};
