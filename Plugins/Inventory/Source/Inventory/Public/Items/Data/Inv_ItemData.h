#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "GameplayTagContainer.h"
#include "Items/Manifest/Inv_ItemManifest.h"
#include "Inv_ItemData.generated.h"

/**
 * DataTable row struct for item definitions.
 * Each row defines a single item type with its base manifest.
 *
 * When ItemType is changed in the DataTable editor:
 * - Old preset fragments are removed
 * - New matching preset fragments are merged directly into ItemManifest
 * - User-defined fragments are preserved
 */
USTRUCT(BlueprintType)
struct INVENTORY_API FInv_ItemData : public FTableRowBase
{
	GENERATED_BODY()

public:
	/** The unique type tag for this item (e.g., Inventory.Item.Weapon.Sword) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (Categories = "Inventory.Item"), Category = "Item")
	FGameplayTag ItemType;

	/** The item's manifest data with all fragments (includes merged presets) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	FInv_ItemManifest ItemManifest;

#if WITH_EDITOR
	virtual void OnDataTableChanged(const UDataTable* InDataTable, const FName InRowName) override;

	/** Rebuild ItemManifest fragments from presets based on current ItemType */
	void RebuildFragmentsFromPresets();
#endif

private:
#if WITH_EDITORONLY_DATA
	/** Cache of the previous ItemType to detect changes */
	FGameplayTag CachedItemType;

	/** Fragment tags that came from presets (not user-defined) */
	TArray<FGameplayTag> PresetFragmentTags;
#endif
};
