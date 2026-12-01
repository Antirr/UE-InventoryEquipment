#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "StructUtils/InstancedStruct.h"
#include "Inv_ItemFragmentPreset.generated.h"

struct FInv_ItemFragment;

/**
 * Data asset containing a preset collection of fragments.
 * Assigned to GameplayTags in DeveloperSettings to auto-apply
 * fragments to items with matching tags.
 */
UCLASS(BlueprintType)
class INVENTORY_API UInv_ItemFragmentPreset : public UDataAsset
{
	GENERATED_BODY()

public:
	/** Description for editor organization */
	UPROPERTY(EditAnywhere, Category = "Preset")
	FText Description;

	/** Fragments to add to items matching this preset's tag */
	UPROPERTY(EditAnywhere, meta = (ExcludeBaseStruct), Category = "Preset")
	TArray<TInstancedStruct<FInv_ItemFragment>> PresetFragments;

	/**
	 * If true, these fragments replace existing fragments of the same FragmentTag.
	 * If false, skip if item already has a fragment with the same FragmentTag.
	 */
	UPROPERTY(EditAnywhere, Category = "Preset")
	bool bOverwriteExisting = false;

	/**
	 * Priority for fragment merging (higher = applied later, can override lower).
	 * GlobalDefaults have priority 0, ItemDefined has priority 100.
	 */
	UPROPERTY(EditAnywhere, Category = "Preset", meta = (ClampMin = "1", ClampMax = "99"))
	int32 MergePriority = 50;

	/** Get the preset fragments array */
	const TArray<TInstancedStruct<FInv_ItemFragment>>& GetPresetFragments() const { return PresetFragments; }

#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif
};
