#pragma once

#include "CoreMinimal.h"
#include "CommonActivatableWidget.h"
#include "CommonInputModeTypes.h"
#include "Input/UIActionBindingHandle.h"
#include "Types/Inv_GridTypes.h"
#include "Inv_InventoryBase.generated.h"

class UInv_HoverItem;
class UInv_InventoryItem;
class UInv_ItemComponent;
class UInv_InventoryVM;
class UInputAction;
struct FInv_SlotAvailabilityResult;

/** Delegate fired when the inventory is closed via user input (key press, back action) */
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnInventoryClosed);

/**
 * Base class for inventory UI widgets.
 * Inherits from UCommonActivatableWidget for proper activation lifecycle and input handling.
 */
UCLASS()
class INVENTORY_API UInv_InventoryBase : public UCommonActivatableWidget
{
	GENERATED_BODY()

public:
	// ============================================
	// Legacy Interface (preserved for compatibility)
	// ============================================

	virtual FInv_SlotAvailabilityResult HasRoomForItem(UInv_ItemComponent* ItemComponent) const { return FInv_SlotAvailabilityResult(); }
	virtual void OnItemHovered(UInv_InventoryItem* InventoryItem) {}
	virtual void OnItemUnhovered() {}
	virtual bool HasHoveredItem() const { return false; }
	virtual UInv_HoverItem* GetHoverItem() const { return nullptr; }
	virtual float GetTileSize() const { return 0.f; }

	// ============================================
	// ViewModel Access
	// ============================================

	/** Get the inventory ViewModel */
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	UInv_InventoryVM* GetInventoryViewModel() const { return InventoryViewModel; }

	/** Set the inventory ViewModel. Stores the VM and calls OnInventoryViewModelSet for Blueprint. */
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	virtual void SetInventoryViewModel(UInv_InventoryVM* InViewModel);

	// ============================================
	// Input Configuration
	// ============================================

	/** Override to return Menu input mode for UI interaction */
	virtual TOptional<FUIInputConfig> GetDesiredInputConfig() const override;

	// ============================================
	// Activation State
	// ============================================

	/** Check if the inventory is currently active (visible in layer stack) */
	UFUNCTION(BlueprintPure, Category = "Inventory")
	bool IsInventoryActive() const { return IsActivated(); }

	/**
	 * Delegate fired when inventory is closed via user input (key press, back action).
	 * Allows InventoryComponent to sync its state when user closes the widget.
	 */
	UPROPERTY(BlueprintAssignable, Category = "Inventory")
	FOnInventoryClosed OnInventoryClosed;

	/**
	 * Blueprint event called when InventoryViewModel is set.
	 * Implement in Blueprint to wire up child widgets (e.g., pass ItemContainerVM to InventoryGrid).
	 */
	UFUNCTION(BlueprintImplementableEvent, Category = "Inventory", meta = (DisplayName = "On Inventory ViewModel Set"))
	void OnInventoryViewModelSet(UInv_InventoryVM* InViewModel);

protected:
	// ============================================
	// CommonActivatableWidget Overrides
	// ============================================

	virtual void NativeOnInitialized() override;
	virtual void NativeOnActivated() override;
	virtual void NativeOnDeactivated() override;
	virtual UWidget* NativeGetDesiredFocusTarget() const override;
	virtual bool NativeOnHandleBackAction() override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

	/** Called when back action is triggered (B button, Escape). Override for custom behavior. */
	virtual void HandleBackAction();

	/** Called when toggle/close action is triggered */
	virtual void HandleCloseAction();

	/** Sync CloseKeys with the PlayerController's ToggleInventoryAction */
	void SyncCloseKeysFromPlayerController(APlayerController* PC);

	/** The ViewModel for this inventory widget */
	UPROPERTY(BlueprintReadOnly, Category = "Inventory")
	TObjectPtr<UInv_InventoryVM> InventoryViewModel;

	/** Input action for closing/toggling the inventory (configurable in Blueprint) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> CloseInventoryAction;

	/** Keys that close the inventory (fallback if no InputAction set) */
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TArray<FKey> CloseKeys;

private:
	/** Handle for close action binding */
	FUIActionBindingHandle CloseActionHandle;
};
