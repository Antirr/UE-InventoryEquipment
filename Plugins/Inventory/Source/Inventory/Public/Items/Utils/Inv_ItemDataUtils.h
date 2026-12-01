#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Engine/DataTable.h"
#include "Inv_ItemDataUtils.generated.h"

struct FInv_ItemData;
struct FInv_ItemManifest;

/**
 * Utility functions for item data operations.
 * Provides Blueprint-accessible functions for resolving DataTable rows
 * and working with item manifests.
 */
UCLASS()
class INVENTORY_API UInv_ItemDataUtils : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * Resolve a DataTable row handle to item data.
	 * @param Handle The row handle to resolve
	 * @param OutItemData The resolved item data (if successful)
	 * @return True if resolution was successful
	 */
	UFUNCTION(BlueprintCallable, Category = "Inventory|ItemData")
	static bool ResolveItemData(const FDataTableRowHandle& Handle, FInv_ItemData& OutItemData);

	/**
	 * Get a merged manifest from a DataTable row handle.
	 * Applies global defaults and tag presets.
	 * @param Handle The row handle to resolve
	 * @param OutManifest The merged manifest (if successful)
	 * @return True if resolution was successful
	 */
	UFUNCTION(BlueprintCallable, Category = "Inventory|ItemData")
	static bool GetMergedManifestFromHandle(const FDataTableRowHandle& Handle, FInv_ItemManifest& OutManifest);

	/**
	 * Find item data by ItemType tag from the configured ItemDataTable.
	 * @param ItemType The item type tag to search for
	 * @param OutItemData The found item data
	 * @return True if item was found
	 */
	UFUNCTION(BlueprintCallable, Category = "Inventory|ItemData")
	static bool FindItemDataByType(const FGameplayTag& ItemType, FInv_ItemData& OutItemData);

	/**
	 * Check if a DataTable row handle is valid and points to an existing row.
	 * @param Handle The row handle to check
	 * @return True if the handle is valid
	 */
	UFUNCTION(BlueprintPure, Category = "Inventory|ItemData")
	static bool IsValidItemDataHandle(const FDataTableRowHandle& Handle);

	/**
	 * Get the configured ItemDataTable from DeveloperSettings.
	 * @return The item DataTable, or nullptr if not configured
	 */
	UFUNCTION(BlueprintCallable, Category = "Inventory|ItemData")
	static UDataTable* GetItemDataTable();
};
