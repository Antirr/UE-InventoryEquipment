// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Blueprint/UserWidget.h"
#include "Inv_HoverItem.generated.h"

class UTextBlock;
class UInv_InventoryItem;
class UInv_ItemVM;
class UImage;
class USizeBox;

/**
 * The hover item is the item that will appear and follow the mouse
 * when an inventory item on the grid has been clicked.
 *
 * Visual bindings (Image_Icon, Text_StackCount) should be done in Blueprint
 * by binding to the ItemViewModel's properties.
 */
UCLASS()
class INVENTORY_API UInv_HoverItem : public UUserWidget
{
	GENERATED_BODY()

public:
	// ============================================
	// ViewModel Binding
	// ============================================

	/** Set the ItemViewModel for this hover item. Visual bindings should be done in Blueprint. */
	UFUNCTION(BlueprintCallable, Category = "HoverItem")
	void SetItemViewModel(UInv_ItemVM* InViewModel);

	/** Set the tile size for proper widget sizing */
	UFUNCTION(BlueprintCallable, Category = "HoverItem")
	void SetTileSize(float InTileSize);

	/** Set the size multiplier for hover item scaling */
	UFUNCTION(BlueprintCallable, Category = "HoverItem")
	void SetSizeMultiplier(float InMultiplier);

	/** Get the bound ItemViewModel */
	UFUNCTION(BlueprintPure, Category = "HoverItem")
	UInv_ItemVM* GetItemViewModel() const { return ItemViewModel; }

	/** Clear the hover item state */
	UFUNCTION(BlueprintCallable, Category = "HoverItem")
	void Clear();

	// ============================================
	// State Accessors (read from ViewModel)
	// ============================================

	/** Get the item type from the ViewModel */
	UFUNCTION(BlueprintPure, Category = "HoverItem")
	FGameplayTag GetItemType() const;

	/** Get the inventory item from the ViewModel */
	UFUNCTION(BlueprintPure, Category = "HoverItem")
	UInv_InventoryItem* GetInventoryItem() const;

	/** Check if stackable (from ViewModel) */
	UFUNCTION(BlueprintPure, Category = "HoverItem")
	bool IsStackable() const;

	/** Get stack count (from ViewModel) */
	UFUNCTION(BlueprintPure, Category = "HoverItem")
	int32 GetStackCount() const;

	/** Get grid dimensions (from ViewModel) */
	UFUNCTION(BlueprintPure, Category = "HoverItem")
	FIntPoint GetGridDimensions() const;

	/** Check if this hover item has a valid item */
	UFUNCTION(BlueprintPure, Category = "HoverItem")
	bool HasValidItem() const { return ItemViewModel != nullptr; }

	// ============================================
	// Grid Position Tracking
	// ============================================

	int32 GetPreviousGridIndex() const { return PreviousGridIndex; }
	void SetPreviousGridIndex(int32 Index) { PreviousGridIndex = Index; }

protected:
	virtual void NativeOnInitialized() override;

	/** Root SizeBox wrapper for proper sizing */
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<USizeBox> SizeBox_Root;

	/** Icon image - bind to ItemViewModel.GetIconBrush() in Blueprint */
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UImage> Image_Icon;

	/** Stack count text - bind to ItemViewModel.GetStackCountText() in Blueprint */
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UTextBlock> Text_StackCount;

private:
	/** Update the SizeBox dimensions based on grid size and tile size */
	void UpdateSizeBox();

	/** The ViewModel for this hover item */
	UPROPERTY()
	TObjectPtr<UInv_ItemVM> ItemViewModel;

	/** The grid index the item was picked up from */
	int32 PreviousGridIndex {INDEX_NONE};

	/** Tile size from the grid (used for computing widget size) */
	float TileSize {44.f};

	/** Size multiplier applied to the calculated widget size */
	float SizeMultiplier {1.0f};
};