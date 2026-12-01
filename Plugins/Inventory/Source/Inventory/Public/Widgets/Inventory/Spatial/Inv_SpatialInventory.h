#pragma once

#include "CoreMinimal.h"
#include "Widgets/Inventory/InventoryBase/Inv_InventoryBase.h"
#include "Types/Inv_GridTypes.h"
#include "GameplayTagContainer.h"
#include "Items/Inv_ItemTags.h"
#include "Inv_SpatialInventory.generated.h"

class UInv_SlottedItem;
class UInv_EquippedGridSlot;
class UInv_ItemDescription;
class UCanvasPanel;
class UButton;
class UCommonButtonBase;
class UInv_InventoryGrid;
class UInv_SelectionVM;
class UInv_ItemContainerVM;

/**
 * Spatial inventory widget with category tabs and grid-based item display.
 * Supports both mouse and keyboard/gamepad navigation via CommonUI.
 */
UCLASS()
class INVENTORY_API UInv_SpatialInventory : public UInv_InventoryBase
{
	GENERATED_BODY()

public:
	// ============================================
	// Widget Lifecycle
	// ============================================

	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	// ============================================
	// ViewModel Binding
	// ============================================

	/** Override to initialize containers when ViewModel is set */
	virtual void SetInventoryViewModel(UInv_InventoryVM* InViewModel) override;

	// ============================================
	// CommonActivatableWidget Overrides
	// ============================================

	virtual void NativeOnDeactivated() override;
	virtual UWidget* NativeGetDesiredFocusTarget() const override;

	// ============================================
	// Mouse Input Handling
	// ============================================

	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnPreviewMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	// ============================================
	// Legacy Interface (preserved for compatibility)
	// ============================================

	virtual FInv_SlotAvailabilityResult HasRoomForItem(UInv_ItemComponent* ItemComponent) const override;
	virtual void OnItemHovered(UInv_InventoryItem* InventoryItem) override;
	virtual void OnItemUnhovered() override;
	virtual bool HasHoveredItem() const override;
	virtual UInv_HoverItem* GetHoverItem() const override;
	virtual float GetTileSize() const override;

	// ============================================
	// Category Navigation (for keyboard/gamepad)
	// ============================================

	/** Navigate to previous category (LB / Q) */
	UFUNCTION(BlueprintCallable, Category = "Inventory|Navigation")
	void NavigateToPreviousCategory();

	/** Navigate to next category (RB / E) */
	UFUNCTION(BlueprintCallable, Category = "Inventory|Navigation")
	void NavigateToNextCategory();

	/** Get the currently active category tag */
	UFUNCTION(BlueprintPure, Category = "Inventory|Navigation")
	FGameplayTag GetActiveCategoryTag() const { return ActiveCategoryTag; }

	/**
	 * Filter/switch inventory display for a category.
	 * - Multi-container mode (player inventory): switches to matching ItemContainerVM
	 * - Single-container mode (chests): filters items within the container
	 * @param CategoryTag The category to filter by (e.g., Inventory.Item.Weapon)
	 */
	UFUNCTION(BlueprintCallable, Category = "Inventory|Navigation")
	void FilterInventoryFor(const FGameplayTag& CategoryTag);

protected:
	// ============================================
	// Back Handler Override
	// ============================================

	virtual void HandleBackAction() override;

private:
	UPROPERTY()
	TArray<TObjectPtr<UInv_EquippedGridSlot>> EquippedGridSlots;

	UPROPERTY(meta=(BindWidgetOptional))
	TObjectPtr<UCanvasPanel> CanvasPanel;

	/** Single inventory grid that displays items from the active ContainerVM */
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget, AllowPrivateAccess = "true"), Category = "Inventory")
	TObjectPtr<UInv_InventoryGrid> InventoryGrid;

	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UButton> Button_Weapons;

	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UButton> Button_Armors;

	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UButton> Button_Consumables;

	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UButton> Button_Resources;

	UPROPERTY(EditAnywhere, Category = "Inventory")
	TSubclassOf<UInv_ItemDescription> ItemDescriptionClass;

	UPROPERTY()
	TObjectPtr<UInv_ItemDescription> ItemDescription;

	UPROPERTY(EditAnywhere, Category = "Inventory")
	TSubclassOf<UInv_ItemDescription> EquippedItemDescriptionClass;

	UPROPERTY()
	TObjectPtr<UInv_ItemDescription> EquippedItemDescription;

	FTimerHandle DescriptionTimer;
	FTimerHandle EquippedDescriptionTimer;

	void ShowEquippedItemDescription(TWeakObjectPtr<UInv_InventoryItem> WeakItem);
	
	UPROPERTY(EditAnywhere, Category = "Inventory")
	float DescriptionTimerDelay = 0.5f;

	UPROPERTY(EditAnywhere, Category = "Inventory")
	float EquippedDescriptionTimerDelay = 0.5f;

	UInv_ItemDescription* GetItemDescription();
	UInv_ItemDescription* GetEquippedItemDescription();

	UFUNCTION()
	void OnWeaponsClicked();

	UFUNCTION()
	void OnArmorsClicked();

	UFUNCTION()
	void OnConsumablesClicked();

	UFUNCTION()
	void OnResourcesClicked();

	UFUNCTION()
	void EquippedGridSlotClicked(UInv_EquippedGridSlot* EquippedGridSlot, const FGameplayTag& EquipmentTypeTag);

	UFUNCTION()
	void EquippedSlottedItemClicked(UInv_SlottedItem* SlottedItem);

	void UpdateCategoryButtonStates();
	void SetItemDescriptionSizeAndPosition(UInv_ItemDescription* Description, UCanvasPanel* Canvas) const;
	void SetEquippedItemDescriptionSizeAndPosition(UInv_ItemDescription* Description, UInv_ItemDescription* EquippedDescription, UCanvasPanel* Canvas) const;
	bool CanEquipHoverItem(UInv_EquippedGridSlot* EquippedGridSlot, const FGameplayTag& EquipmentTypeTag) const;
	UInv_EquippedGridSlot* FindSlotWithEquippedItem(UInv_InventoryItem* EquippedItem) const;
	void ClearSlotOfItem(UInv_EquippedGridSlot* EquippedGridSlot);
	void RemoveEquippedSlottedItem(UInv_SlottedItem* SlottedItem);
	void MakeEquippedSlottedItem(UInv_SlottedItem* OldSlottedItem, UInv_EquippedGridSlot* EquippedGridSlot, UInv_InventoryItem* ItemToEquip);
	void BroadcastSlotClickedDelegates(UInv_InventoryItem* ItemToEquip, UInv_InventoryItem* ItemToUnequip) const;

	/** Selection ViewModel for tracking UI state */
	UPROPERTY(Transient)
	TObjectPtr<UInv_SelectionVM> SelectionVM;

	/** Currently active category tag for navigation */
	UPROPERTY(BlueprintReadOnly, meta = (AllowPrivateAccess = "true"), Category = "Inventory")
	FGameplayTag ActiveCategoryTag;

	/** Ordered list of category tags for LB/RB navigation */
	UPROPERTY()
	TArray<FGameplayTag> CategoryOrder;

	/** Get button for a category tag */
	UButton* GetButtonForCategoryTag(const FGameplayTag& CategoryTag) const;

	/** Initialize ViewModels and category order from InventoryVM */
	void InitializeViewModels();

	/** Build the CategoryOrder array based on available containers */
	void BuildCategoryOrder();

	/** Handle SelectionVM selection changes - shows/hides ItemDescription */
	UFUNCTION()
	void OnSelectionChanged(UInv_ItemVM* SelectedItemVM, UInv_GridSlotVM* SelectedSlotVM);
};