// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Widgets/Utils/Inv_WidgetUtils.h"
#include "Inv_InventoryStatics.generated.h"

class UInv_InventoryBase;
class UInv_HoverItem;
class UInv_InventoryItem;
class UInv_WidgetUtils;
class UInv_ItemComponent;
class UInv_SelectionVM;
class UInv_InventoryComponent;
class UInv_ItemVM;

/**
 *
 */
UCLASS()
class INVENTORY_API UInv_InventoryStatics : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	static UInv_InventoryComponent* GetInventoryComponent(const APlayerController* PlayerController);

	/** Get the ItemType tag from an ItemComponent's manifest */
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	static FGameplayTag GetItemTypeFromItemComponent(UInv_ItemComponent* ItemComp);

	template<typename T, typename FuncT>
	static void ForEach2D(TArray<T>& Array, int32 Index, const FIntPoint& Range2D, int32 GridColumns, const FuncT& Function);

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	static void ItemHovered(APlayerController* PC, UInv_InventoryItem* Item);

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	static void ItemUnHovered(APlayerController* PC);

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	static UInv_HoverItem* GetHoverItem(APlayerController* PC);

	static UInv_InventoryBase* GetInventoryWidget(APlayerController* PC);

	/**
	 * Get the SelectionVM for a player controller.
	 * The SelectionVM tracks the currently selected/hovered items and slots.
	 * Each local player has their own SelectionVM instance.
	 *
	 * @param PC The player controller to get the SelectionVM for
	 * @return The SelectionVM, or nullptr if not available
	 */
	UFUNCTION(BlueprintPure, Category = "Inventory|Selection", meta = (DisplayName = "Get Selection ViewModel"))
	static UInv_SelectionVM* GetSelectionVM(APlayerController* PC);

	/**
	 * Get the SelectionVM for the local player (no parameters needed).
	 * Automatically gets the first local player's SelectionVM.
	 * Use this for simpler Blueprint access when you don't need to specify which player.
	 *
	 * @param WorldContextObject Any UObject to get world context from (auto-filled by Blueprint)
	 * @return The local player's SelectionVM, or nullptr if not available
	 */
	UFUNCTION(BlueprintPure, Category = "Inventory|Selection", meta = (WorldContext = "WorldContextObject", DisplayName = "Get Local Selection ViewModel", CompactNodeTitle = "SelectionVM"))
	static UInv_SelectionVM* GetLocalSelectionVM(const UObject* WorldContextObject);

	// ============================================
	// Unified PickUp/Clear Item Management
	// ============================================

	/**
	 * Pick up an item - sets SelectionVM.PickedUpItem AND creates HoverItem widget.
	 * Uses HoverItemWidgetClass and HoverItemSize from Inventory Project Settings.
	 * This is the single entry point for picking up items.
	 *
	 * @param WorldContext Any UObject to get world context from
	 * @param ItemVM The ItemVM to pick up
	 * @param SourceSlotIndex The grid index the item was picked up from (for return behavior)
	 */
	UFUNCTION(BlueprintCallable, Category = "Inventory|Selection", meta = (WorldContext = "WorldContext"))
	static void PickUpItem(UObject* WorldContext, UInv_ItemVM* ItemVM, int32 SourceSlotIndex = -1);

	/**
	 * Pick up an item with explicit HoverItem configuration.
	 * Use this overload when you have specific HoverItem widget class and size settings.
	 *
	 * @param WorldContext Any UObject to get world context from
	 * @param ItemVM The ItemVM to pick up
	 * @param HoverItemClass The widget class to use for the HoverItem
	 * @param TileSize Size of each tile (for HoverItem sizing)
	 * @param SizeMultiplier Optional multiplier for HoverItem size
	 * @param SourceSlotIndex The grid index the item was picked up from (for return behavior)
	 */
	static void PickUpItemWithConfig(UObject* WorldContext, UInv_ItemVM* ItemVM,
		TSubclassOf<UInv_HoverItem> HoverItemClass, float TileSize, float SizeMultiplier = 1.0f, int32 SourceSlotIndex = -1);

	/**
	 * Clear the picked up item - clears SelectionVM.PickedUpItem AND destroys HoverItem widget.
	 * This is the single entry point for clearing picked up items.
	 *
	 * @param WorldContext Any UObject to get world context from
	 */
	UFUNCTION(BlueprintCallable, Category = "Inventory|Selection", meta = (WorldContext = "WorldContext"))
	static void ClearPickedUpItem(UObject* WorldContext);

	/**
	 * Check if there is currently a picked up item.
	 *
	 * @param WorldContext Any UObject to get world context from
	 * @return True if an item is currently picked up
	 */
	UFUNCTION(BlueprintPure, Category = "Inventory|Selection", meta = (WorldContext = "WorldContext"))
	static bool HasPickedUpItem(UObject* WorldContext);

	/**
	 * Get the current HoverItem widget (global accessor).
	 *
	 * @return The current HoverItem widget, or nullptr if none
	 */
	UFUNCTION(BlueprintPure, Category = "Inventory|Selection")
	static UInv_HoverItem* GetGlobalHoverItem();

	/**
	 * Register an externally-created HoverItem widget.
	 * Used by widgets that create their own HoverItem (like InventoryGrid) to ensure
	 * ClearPickedUpItem can properly clear it.
	 *
	 * @param InHoverItem The HoverItem widget to register
	 */
	static void SetGlobalHoverItem(UInv_HoverItem* InHoverItem);

private:
	/** Simple static - one HoverItem per game process. Works for MP since each client has own process. */
	static TWeakObjectPtr<UInv_HoverItem> GlobalHoverItem;
};

template<typename T, typename FuncT>
void UInv_InventoryStatics::ForEach2D(TArray<T>& Array, int32 Index, const FIntPoint& Range2D, int32 GridColumns, const FuncT& Function)
{
	for (int32 j = 0; j < Range2D.Y; ++j)
	{
		for (int32 i = 0; i < Range2D.X; ++i)
		{
			const FIntPoint Coordinates = UInv_WidgetUtils::GetPositionFromIndex(Index, GridColumns) + FIntPoint(i, j);
			const int32 TileIndex = UInv_WidgetUtils::GetIndexFromPosition(Coordinates, GridColumns);
			if (Array.IsValidIndex(TileIndex))
			{
				Function(Array[TileIndex]);
			}
		}
	}
}