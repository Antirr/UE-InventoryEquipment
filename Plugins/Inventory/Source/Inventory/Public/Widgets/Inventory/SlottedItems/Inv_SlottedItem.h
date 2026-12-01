#pragma once

#include "CoreMinimal.h"
#include "Widgets/Common/Inv_FocusableWidget.h"
#include "Inv_SlottedItem.generated.h"

class UTextBlock;
class UInv_InventoryItem;
class UInv_ItemVM;
class UInv_SelectionVM;
class UInv_HotbarSlotVM;
class UImage;

/**
 * Determines what happens when a SlottedItem is clicked.
 */
UENUM(BlueprintType)
enum class EInv_SlottedItemClickMode : uint8
{
	/** Default inventory behavior - pick up item for drag, or swap if holding */
	PickUp,

	/** HUD hotbar behavior - activate/use the item */
	Activate,

	/** EquipSelect mode - auto-equip to the active EquipSlot */
	Equip,

	/** No click response */
	Disabled
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSlottedItemFocusEvent, int32, GridIndex);

/**
 * Slotted item widget representing an item in the inventory grid.
 * Thin view layer that forwards all input to SelectionVM.
 *
 * Design:
 * - Widget binds to ItemVM for visual state (icon, stack count)
 * - All input handling routes through SelectionVM
 * - Visual bindings done in Blueprint via FieldNotify
 */
UCLASS()
class INVENTORY_API UInv_SlottedItem : public UInv_FocusableWidget
{
	GENERATED_BODY()

public:
	// ============================================
	// Widget Lifecycle
	// ============================================

	virtual void NativeOnInitialized() override;

	// ============================================
	// ViewModel Binding
	// ============================================

	/** Set the ItemViewModel for this slotted item. Visual bindings should be done in Blueprint. */
	UFUNCTION(BlueprintCallable, Category = "SlottedItem")
	void SetItemViewModel(UInv_ItemVM* InViewModel);

	/** Get the bound ItemViewModel */
	UFUNCTION(BlueprintPure, Category = "SlottedItem")
	UInv_ItemVM* GetItemViewModel() const { return ItemViewModel; }

	/** Called when an ItemViewModel is assigned. Override in Blueprint to set up bindings. */
	UFUNCTION(BlueprintImplementableEvent, Category = "SlottedItem")
	void OnItemViewModelSet(UInv_ItemVM* InViewModel);

	/** Called when the ItemViewModel is cleared. Override in Blueprint to clear bindings. */
	UFUNCTION(BlueprintImplementableEvent, Category = "SlottedItem")
	void OnItemViewModelCleared();

	/** Get the inventory item from the ViewModel (convenience accessor) */
	UFUNCTION(BlueprintPure, Category = "SlottedItem")
	UInv_InventoryItem* GetInventoryItem() const;

	// ============================================
	// Grid Position
	// ============================================

	void SetGridIndex(int32 Index) { GridIndex = Index; }
	int32 GetGridIndex() const { return GridIndex; }

	// ============================================
	// Click Mode
	// ============================================

	/** Get the current click mode */
	UFUNCTION(BlueprintPure, Category = "SlottedItem")
	EInv_SlottedItemClickMode GetClickMode() const { return ClickMode; }

	/** Set the click mode */
	UFUNCTION(BlueprintCallable, Category = "SlottedItem")
	void SetClickMode(EInv_SlottedItemClickMode NewMode) { ClickMode = NewMode; }

	// ============================================
	// Hover/Selection Behavior
	// ============================================

	/**
	 * Whether hovering this item shows the ItemDescription panel.
	 * Set to false for EquipSlot items where we don't want hover feedback.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SlottedItem|Behavior")
	bool bShowDescriptionOnHover = true;

	/**
	 * Whether right-click shows the popup menu.
	 * Set to false for EquipSlot items or HUD items.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SlottedItem|Behavior")
	bool bAllowContextMenu = true;

	// ============================================
	// HotBar Support
	// ============================================

	/**
	 * Optional HotbarSlotVM for hotbar items.
	 * When set, Activate mode will call UseSlot on the hotbar.
	 */
	UFUNCTION(BlueprintCallable, Category = "SlottedItem|Hotbar")
	void SetHotbarSlotVM(UInv_HotbarSlotVM* InHotbarSlotVM);

	/** Get the HotbarSlotVM if set */
	UFUNCTION(BlueprintPure, Category = "SlottedItem|Hotbar")
	UInv_HotbarSlotVM* GetHotbarSlotVM() const { return HotbarSlotVM; }

	// ============================================
	// Events
	// ============================================

	/** Called when item is activated (Activate mode click) */
	DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSlottedItemActivated, UInv_ItemVM*, ItemVM);
	UPROPERTY(BlueprintAssignable, Category = "SlottedItem|Events")
	FOnSlottedItemActivated OnItemActivated;

	/** Called when this SlottedItem is clicked (any mode) */
	DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSlottedItemClicked, UInv_SlottedItem*, SlottedItem);
	UPROPERTY(BlueprintAssignable, Category = "SlottedItem|Events")
	FOnSlottedItemClicked OnSlottedItemClicked;

	/** Called when context action (right-click) is triggered - for popup handling */
	DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnSlottedItemContextAction, UInv_SlottedItem*, SlottedItem, UInv_ItemVM*, ItemVM);
	UPROPERTY(BlueprintAssignable, Category = "SlottedItem|Events")
	FOnSlottedItemContextAction OnContextAction;

	// Focus events for external listeners
	FOnSlottedItemFocusEvent OnSlottedItemFocused;
	FOnSlottedItemFocusEvent OnSlottedItemUnfocused;

protected:
	/** Icon image - bind to ItemViewModel.GetIconBrush() in Blueprint */
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UImage> Image_Icon;

	/** Stack count text - bind to ItemViewModel.GetStackCountText() in Blueprint */
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UTextBlock> Text_StackCount;

	// ============================================
	// UInv_FocusableWidget Overrides
	// ============================================

	virtual void HandleClicked() override;
	virtual void HandleContextAction() override;
	virtual void HandleHovered() override;
	virtual void HandleUnhovered() override;
	virtual void HandleFocused() override;
	virtual void HandleUnfocused() override;

private:
	int32 GridIndex = INDEX_NONE;

	/** The ViewModel for this slotted item */
	UPROPERTY()
	TObjectPtr<UInv_ItemVM> ItemViewModel;

	/** Optional HotbarSlotVM for hotbar items */
	UPROPERTY()
	TObjectPtr<UInv_HotbarSlotVM> HotbarSlotVM;

	/** Click behavior mode */
	UPROPERTY(EditAnywhere, Category = "SlottedItem|Behavior")
	EInv_SlottedItemClickMode ClickMode = EInv_SlottedItemClickMode::PickUp;

	/** Cached SelectionVM for routing input */
	UPROPERTY()
	TObjectPtr<UInv_SelectionVM> CachedSelectionVM;

	/** Get or cache the SelectionVM */
	UInv_SelectionVM* GetSelectionVM();

	/** Handle click in PickUp mode */
	void HandleClickPickUp();

	/** Handle click in Activate mode */
	void HandleClickActivate();

	/** Handle click in Equip mode */
	void HandleClickEquip();
};
