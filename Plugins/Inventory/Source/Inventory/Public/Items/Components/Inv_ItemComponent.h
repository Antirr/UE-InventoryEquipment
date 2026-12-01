#pragma once

#include "CoreMinimal.h"
#include "Interaction/Inv_Interactable.h"
#include "Items/Manifest/Inv_ItemManifest.h"
#include "Engine/DataTable.h"

#include "Inv_ItemComponent.generated.h"

class UInv_InventoryItem;


/**
 * Component that represents an item in the world.
 * Data-driven via DataTable with dirty state tracking.
 * Implements IInv_Interactable to allow player pickup.
 */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent), Blueprintable)
class INVENTORY_API UInv_ItemComponent : public UActorComponent, public IInv_Interactable
{
	GENERATED_BODY()

public:
	UInv_ItemComponent();
	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;

	// ============================================
	// Data Access
	// ============================================

	/** Get the DataTable row handle for this item */
	UFUNCTION(BlueprintPure, Category = "Inventory")
	const FDataTableRowHandle& GetItemDataHandle() const { return ItemDataHandle; }

	/** Get the runtime manifest */
	UFUNCTION(BlueprintPure, Category = "Inventory")
	const FInv_ItemManifest& GetItemManifest() const { return ItemManifest; }

	/** Get mutable manifest - automatically marks item as dirty */
	FInv_ItemManifest& GetItemManifestMutable();

	/** Check if item has been modified from its DataTable definition (any fragment is dirty) */
	UFUNCTION(BlueprintPure, Category = "Inventory")
	bool IsDirty() const;

	// ============================================
	// Initialization
	// ============================================

	/** Initialize from a DataTable row handle */
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void InitFromDataTable(const FDataTableRowHandle& Handle);

	/** Initialize with a pre-built manifest (for spawned/dropped items) - marks as dirty */
	void InitItemManifest(FInv_ItemManifest CopiedManifest);

	/**
	 * Initialize with an existing InventoryItem (for dropped items from inventory).
	 * Takes ownership of the InventoryItem - it will be returned by TakeInventoryItem() on pickup.
	 * @param InInventoryItem The existing InventoryItem to transfer to this world item
	 */
	void InitWithInventoryItem(UInv_InventoryItem* InInventoryItem);

	/**
	 * Manifest all fragments for world items.
	 * - Calls Manifest() on static fragments (randomization, etc.)
	 * - Creates dynamic UObject fragments from Defs
	 * - Calls OnManifest() on dynamic fragments (registers with tick manager, starts timers)
	 * Call this after InitFromDataTable for world items that need active fragments.
	 */
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void ManifestFragments();

	/**
	 * Get the pre-created InventoryItem (available after ManifestFragments is called).
	 * Returns nullptr if not yet manifested.
	 */
	UFUNCTION(BlueprintPure, Category = "Inventory")
	UInv_InventoryItem* GetInventoryItem() const { return CachedInventoryItem; }

	/**
	 * Take ownership of the pre-created InventoryItem for transfer to inventory.
	 * Clears the cached reference after returning.
	 * The caller is responsible for re-outing the item to the new owner.
	 */
	UInv_InventoryItem* TakeInventoryItem();

	/** Check if the InventoryItem has been created */
	bool HasInventoryItem() const { return CachedInventoryItem != nullptr; }

	// ============================================
	// Dirty State Management
	// ============================================

	/** Mark all fragments as dirty */
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void MarkDirty();

	// ============================================
	// Interaction
	// ============================================

	FString GetPickupMessage() const { return PickupMessage; }
	void PickedUp();

	/** Handle player interaction - attempts to add item to inventory */
	virtual void Interact_Implementation(APlayerController* Interactor) override;

	/** Return the pickup message for HUD display */
	virtual FText GetInteractionMessage_Implementation() const override;

	/** Check if player can pick up this item */
	virtual bool CanInteract_Implementation(APlayerController* Interactor) const override;

protected:
	UFUNCTION(BlueprintImplementableEvent, Category = "Inventory")
	void OnPickedUp();

#if WITH_EDITOR
	virtual void PreEditChange(FProperty* PropertyAboutToChange) override;
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
	virtual void PostLoad() override;
	virtual void BeginDestroy() override;

	// ============================================
	// Fragment-Level Dirty State (Editor Only)
	// ============================================

	/** Check if a specific fragment is dirty (modified from DataTable) */
	bool IsFragmentDirty(int32 FragmentIndex) const;

	/** Check if any fragment is dirty */
	bool HasAnyDirtyFragments() const;

	/** Get all dirty fragment indices */
	const TSet<int32>& GetDirtyFragmentIndices() const { return DirtyFragmentIndices; }

	/** Clear dirty flag for a specific fragment and optionally refresh from DataTable */
	UFUNCTION(CallInEditor, Category = "Dirty State")
	void ClearFragmentDirty(int32 FragmentIndex, bool bRefreshFromDataTable = true);

	/** Clear all dirty flags and refresh all fragments from DataTable */
	UFUNCTION(CallInEditor, Category = "Dirty State")
	void ClearAllDirtyFragments();

	/** Rebuild the visual dirty state display array */
	void UpdateDirtyStateDisplay();

private:
	/** Mark a specific fragment as dirty */
	void MarkFragmentDirty(int32 FragmentIndex);

	/** Refresh only non-dirty fragments from DataTable */
	void RefreshNonDirtyFragmentsFromDataTable();

	/** Refresh a single fragment from DataTable */
	void RefreshFragmentFromDataTable(int32 FragmentIndex);

	/** Handle DataTable modifications (defers refresh to next tick for data commit) */
	void OnDataTableModified(UObject* Object);
	FDelegateHandle DataTableChangedHandle;

	/** Prevents PostEditChangeProperty from marking dirty during programmatic refresh */
	bool bIsRefreshingManifest = false;

	/** Cached fragment hashes for comparison in PostEditChangeProperty */
	TArray<uint32> CachedFragmentHashes;
#endif

#if WITH_EDITORONLY_DATA
	/**
	 * Set of fragment indices that have been modified from DataTable defaults.
	 * Serialized so it survives editor operations like DataTable modifications.
	 */
	UPROPERTY()
	TSet<int32> DirtyFragmentIndices;

	/**
	 * Shows which fragment indices have been modified from DataTable.
	 * Empty means all fragments match DataTable.
	 */
	UPROPERTY(VisibleAnywhere, Category = "Inventory", meta = (DisplayName = "Dirty Fragments", DisplayAfter = "ItemManifest"))
	FString DirtyFragmentsDisplay;
#endif

private:
	/**
	 * Reference to DataTable row (editor-selectable).
	 * If set, the item's manifest is built from this row on BeginPlay.
	 */
	UPROPERTY(EditAnywhere, Replicated, Category = "Inventory", meta = (RowType = "/Script/Inventory.Inv_ItemData"))
	FDataTableRowHandle ItemDataHandle;

	/**
	 * Runtime manifest (replicated, persisted).
	 * Dirty fragments are preserved; non-dirty fragments update from DataTable.
	 */
	UPROPERTY(EditAnywhere, Replicated, SaveGame, Category = "Inventory")
	FInv_ItemManifest ItemManifest;

	UPROPERTY(EditAnywhere, Category = "Inventory")
	FString PickupMessage = TEXT("E - Pickup");

	/**
	 * Enable detailed fragment logging for debugging.
	 * When true, logs all fragments and their values on BeginPlay and pickup.
	 */
	UPROPERTY(EditAnywhere, Category = "Inventory|Debug")
	bool bDebugLogFragments = false;

	/** Pre-created InventoryItem (created by ManifestFragments, transferred on pickup) */
	UPROPERTY()
	TObjectPtr<UInv_InventoryItem> CachedInventoryItem;

	/** Build the manifest from DataTable if not dirty */
	void InitializeFromDataTable();

	/** Log all fragment information for debugging */
	void LogFragmentDebugInfo(const FString& Context) const;
};