#pragma once

#include "CoreMinimal.h"
#include "InventoryManagement/FastArray/Inv_FastArray.h"
#include "Items/Manifest/Inv_ItemManifest.h"
#include "Types/Inv_GridTypes.h"
#include "Engine/DataTable.h"

#include "Inv_InventoryComponent.generated.h"

class UInv_ItemComponent;
class UInv_InventoryItem;
class UInv_InventoryBase;
class UInv_InventoryVM;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnInventoryItemChange, UInv_InventoryItem*, Item);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FNoRoomInInventory);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnStackChange, const FInv_SlotAvailabilityResult&, Result);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnInventoryMenuToggled, bool, bOpen);

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent), Blueprintable)
class INVENTORY_API UInv_InventoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UInv_InventoryComponent();
	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Inventory")
	void TryAddItem(UInv_ItemComponent* ItemComponent);

	UFUNCTION(Server, Reliable)
	void Server_AddNewItem(UInv_ItemComponent* ItemComponent, int32 StackCount, int32 Remainder);

	UFUNCTION(Server, Reliable)
	void Server_AddStacksToItem(UInv_ItemComponent* ItemComponent, int32 StackCount, int32 Remainder);

	UFUNCTION(Server, Reliable)
	void Server_DropItem(UInv_InventoryItem* Item, int32 StackCount);

	UFUNCTION(Server, Reliable)
	void Server_ConsumeItem(UInv_InventoryItem* Item);


	/**
	 * Split a stackable item into a new item.
	 * Creates a new InventoryItem with SplitAmount stacks, reduces source item's stack count.
	 * @param SourceItem The item to split from
	 * @param SplitAmount The number of stacks to split off
	 */
	UFUNCTION(Server, Reliable)
	void Server_SplitItem(UInv_InventoryItem* SourceItem, int32 SplitAmount);

	/** Delegate broadcast when an item is split - UI can use this to pick up the new item */
	DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnItemSplit, UInv_InventoryItem*, NewItem, UInv_InventoryItem*, SourceItem);
	FOnItemSplit OnItemSplit;

	void ToggleInventoryMenu();
	void AddRepSubObj(UObject* SubObj);
	void SpawnDroppedItem(UInv_InventoryItem* Item, int32 StackCount);
	UInv_InventoryBase* GetInventoryMenu() const { return InventoryMenu; }
	bool IsMenuOpen() const { return bInventoryOpen; }

	/** Get all items in the inventory */
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	TArray<UInv_InventoryItem*> GetAllItems() const { return InventoryList.GetAllItems(); }

	// ============================================
	// ViewModel Access
	// ============================================

	/** Get the InventoryViewModel. Creates it if needed. */
	UFUNCTION(BlueprintCallable, Category = "Inventory|ViewModel")
	UInv_InventoryVM* GetInventoryViewModel();

	/** Check if ViewModel exists (without creating it) */
	UFUNCTION(BlueprintPure, Category = "Inventory|ViewModel")
	bool HasInventoryViewModel() const { return InventoryViewModel != nullptr; }

	// ============================================
	// Grid Configuration
	// ============================================

	/** Get default grid rows */
	UFUNCTION(BlueprintPure, Category = "Inventory|Grid")
	int32 GetDefaultGridRows() const { return DefaultGridRows; }

	/** Get default grid columns */
	UFUNCTION(BlueprintPure, Category = "Inventory|Grid")
	int32 GetDefaultGridColumns() const { return DefaultGridColumns; }

	// ============================================
	// HoverItem Configuration
	// ============================================

	/** Get the default tile size for hover items */
	UFUNCTION(BlueprintPure, Category = "Inventory|HoverItem")
	float GetHoverItemTileSize() const { return HoverItemTileSize; }

	/** Get the size multiplier applied to hover items (affected by GridFragment) */
	UFUNCTION(BlueprintPure, Category = "Inventory|HoverItem")
	float GetHoverItemSizeMultiplier() const { return HoverItemSizeMultiplier; }

	// ============================================
	// Delegates
	// ============================================

	FOnInventoryItemChange OnItemAdded;
	FOnInventoryItemChange OnItemRemoved;
	FNoRoomInInventory OnNoRoomInInventory;
	FOnStackChange OnStackChange;
	FOnInventoryMenuToggled OnInventoryMenuToggled;

protected:
	virtual void BeginPlay() override;

private:
	TWeakObjectPtr<APlayerController> OwningController;

	UPROPERTY(Replicated)
	FInv_InventoryFastArray InventoryList;

	UPROPERTY()
	TObjectPtr<UInv_InventoryBase> InventoryMenu;

	/** The inventory widget class to show when ToggleInventory is called */
	UPROPERTY(EditAnywhere, Category = "Inventory")
	TSubclassOf<UInv_InventoryBase> InventoryMenuClass;

	bool bInventoryOpen;
	void CreateInventoryWidget();
	void OpenInventoryMenu();
	void CloseInventoryMenu();

	/** Called when the inventory widget closes itself via user input (key press, back action) */
	UFUNCTION()
	void OnInventoryWidgetClosed();

	UPROPERTY(EditAnywhere, Category = "Inventory")
	float DropSpawnAngleMin = -85.f;
	UPROPERTY(EditAnywhere, Category = "Inventory")
	float DropSpawnAngleMax = 85.f;

	UPROPERTY(EditAnywhere, Category = "Inventory")
	float DropSpawnDistanceMin = 10.f;
	UPROPERTY(EditAnywhere, Category = "Inventory")
	float DropSpawnDistanceMax = 50.f;

	UPROPERTY(EditAnywhere, Category = "Inventory")
	float RelativeSpawnElevation = 70.f;

	// ============================================
	// ViewModel (owned by this component)
	// ============================================

	/** The InventoryViewModel - created in BeginPlay for local controllers */
	UPROPERTY(Transient)
	TObjectPtr<UInv_InventoryVM> InventoryViewModel;

	/** Create the ViewModel if it doesn't exist */
	void EnsureViewModelCreated();

	/** Cleanup the ViewModel */
	void DestroyViewModel();

	// ============================================
	// Grid Configuration
	// ============================================

	/** Default grid dimensions (used by ViewModel) */
	UPROPERTY(EditAnywhere, Category = "Inventory|Grid")
	int32 DefaultGridRows = 10;

	UPROPERTY(EditAnywhere, Category = "Inventory|Grid")
	int32 DefaultGridColumns = 10;

	// ============================================
	// HoverItem Configuration
	// ============================================

	/** Default tile size for hover items (in pixels). This is the base size before GridFragment sizing is applied. */
	UPROPERTY(EditAnywhere, Category = "Inventory|HoverItem", meta = (ClampMin = "16.0", ClampMax = "256.0"))
	float HoverItemTileSize = 44.f;

	/** Multiplier applied to hover item size. Set > 1.0 to make hover items larger than grid slots. */
	UPROPERTY(EditAnywhere, Category = "Inventory|HoverItem", meta = (ClampMin = "0.5", ClampMax = "3.0"))
	float HoverItemSizeMultiplier = 1.0f;

	// ============================================
	// Default Items
	// ============================================

	/**
	 * Items to add to the inventory when the game starts.
	 * References DataTable rows for data-driven configuration.
	 * Useful for testing or giving players starting gear.
	 */
	UPROPERTY(EditAnywhere, Category = "Inventory|Default Items", meta = (RowType = "/Script/Inventory.Inv_ItemData"))
	TArray<FDataTableRowHandle> DefaultItems;

	/** Add default items to inventory (called in BeginPlay on server) */
	void AddDefaultItems();

	// ============================================
	// Slot Management (Server-side placement)
	// ============================================

	/**
	 * Find the first available slot for an item of given size and category.
	 * Only checks items of the SAME category - different categories have separate slot spaces.
	 * @param ItemSize The grid size of the item (width, height)
	 * @param ItemCategory The category tag of the item (e.g., Inventory.Item.Weapon)
	 * @return The slot index, or INDEX_NONE if no space available
	 */
	int32 FindFirstAvailableSlot(const FIntPoint& ItemSize, const FGameplayTag& ItemCategory) const;

	/** Check if a specific slot is occupied by an item of the given category */
	bool IsSlotOccupiedInCategory(int32 SlotIndex, const FGameplayTag& CategoryTag) const;

	/** Get set of occupied slot indices for items matching the given category */
	TSet<int32> GetOccupiedSlotsForCategory(const FGameplayTag& CategoryTag) const;

	// ============================================
	// Tick Fragment Management
	// ============================================

	/**
	 * Register an item's tick fragments for periodic updates.
	 * Called automatically when items with TickFragments are added.
	 * @param Item The inventory item to register
	 */
	void RegisterTickableItem(UInv_InventoryItem* Item);

	/**
	 * Unregister an item's tick fragments from updates.
	 * Called automatically when items are removed.
	 * @param Item The inventory item to unregister
	 */
	void UnregisterTickableItem(UInv_InventoryItem* Item);

	/** Timer handle for fragment tick updates */
	FTimerHandle FragmentTickTimer;

	/** Base tick rate for fragment updates (seconds) */
	UPROPERTY(EditAnywhere, Category = "Inventory|Tick", meta = (ClampMin = "0.1"))
	float FragmentTickRate = 1.0f;

	/** Items registered for tick updates (weak references) */
	UPROPERTY(Transient)
	TArray<TWeakObjectPtr<UInv_InventoryItem>> TickableItems;

	/** Called by timer to update all tick fragments */
	void OnFragmentTick();

	/** Start the fragment tick timer if not already running */
	void EnsureTickTimerRunning();

	/** Stop the fragment tick timer */
	void StopTickTimer();
};
