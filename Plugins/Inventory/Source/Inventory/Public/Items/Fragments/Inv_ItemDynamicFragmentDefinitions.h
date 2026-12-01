#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Items/Fragments/Inv_FragmentTags.h"
#include "Items/Fragments/Inv_ItemFragment.h"
#include "Inv_ItemDynamicFragmentDefinitions.generated.h"

class UInv_DynamicFragment;
class UInv_InventoryItem;


// ============================================
// Base Dynamic Fragment Definition
// ============================================

/**
 * Base struct for dynamic fragment definitions - editable in DataTables.
 * Inherits from FInv_InventoryItemFragment so it can be placed in the same
 * Fragments array as static fragments.
 *
 * Each derived struct contains configuration data and creates its corresponding
 * UObject at manifest time via ManifestDynamic().
 *
 * This base class is hidden from the editor dropdown - only derived types are selectable.
 */
USTRUCT(BlueprintType, meta = (Hidden))
struct INVENTORY_API FInv_DynamicFragmentDef : public FInv_InventoryItemFragment
{
	GENERATED_BODY()

public:
	virtual ~FInv_DynamicFragmentDef() = default;

	/**
	 * Create the runtime UObject fragment from this definition and add it to the InventoryItem.
	 * @param Item The inventory item to add the dynamic fragment to
	 * @return The created UObject fragment, or nullptr if creation failed
	 */
	virtual UInv_DynamicFragment* ManifestDynamic(UInv_InventoryItem* Item) const { return nullptr; }

	/** Check if this is a dynamic fragment definition */
	bool IsDynamicFragment() const { return true; }
};


// ============================================
// Tick Fragment Definition
// ============================================

/**
 * Tick fragment configuration - creates UInv_TickFragment at runtime.
 * Base for fragments that need periodic updates.
 */
USTRUCT(BlueprintType, meta = (DisplayName = "Tick Fragment (Dynamic)"))
struct INVENTORY_API FInv_TickFragmentDef : public FInv_DynamicFragmentDef
{
	GENERATED_BODY()

	FInv_TickFragmentDef()
	{
		SetFragmentTag(FragmentTags::TickFragment);
	}

	/** Whether ticking is enabled by default */
	UPROPERTY(EditAnywhere, Category = "Tick")
	bool bShouldTick = true;

	/** How often to tick in seconds (0.2 = 5 times per second) */
	UPROPERTY(EditAnywhere, Category = "Tick", meta = (ClampMin = "0.05", ClampMax = "10.0"))
	float TickPeriod = 0.2f;

	virtual UInv_DynamicFragment* ManifestDynamic(UInv_InventoryItem* Item) const override;
};


// ============================================
// Timer Fragment Definition
// ============================================

/**
 * Timer fragment configuration - creates UInv_TimerFragment at runtime.
 * Countdown timer with completion callback.
 */
USTRUCT(BlueprintType, meta = (DisplayName = "Timer Fragment (Dynamic)"))
struct INVENTORY_API FInv_TimerFragmentDef : public FInv_TickFragmentDef
{
	GENERATED_BODY()

	FInv_TimerFragmentDef()
	{
		SetFragmentTag(FragmentTags::TimerFragment);
	}

	/** Total duration in seconds */
	UPROPERTY(EditAnywhere, Category = "Timer", meta = (ClampMin = "0.0"))
	float Duration = 60.0f;

	/** Start timer automatically on manifest */
	UPROPERTY(EditAnywhere, Category = "Timer")
	bool bAutoStart = false;

	/** Loop the timer when it completes */
	UPROPERTY(EditAnywhere, Category = "Timer")
	bool bLooping = false;

	virtual UInv_DynamicFragment* ManifestDynamic(UInv_InventoryItem* Item) const override;
};


// ============================================
// Perishable Fragment Definition
// ============================================

/** What happens when the item spoils */
UENUM(BlueprintType)
enum class EInv_SpoilBehavior : uint8
{
	/** Just mark as spoiled, do nothing else */
	MarkSpoiled,
	/** Remove from tick manager, stop updating */
	StopTicking,
	/** Destroy the item entirely */
	DestroyItem,
	/** Convert to a spoiled version (requires SpoiledItemType tag) */
	ConvertToSpoiled
};

/**
 * Perishable fragment configuration - creates UInv_PerishableFragment at runtime.
 * Items that decay/spoil over time.
 */
USTRUCT(BlueprintType, meta = (DisplayName = "Perishable Fragment (Dynamic)"))
struct INVENTORY_API FInv_PerishableFragmentDef : public FInv_TimerFragmentDef
{
	GENERATED_BODY()

	FInv_PerishableFragmentDef()
	{
		SetFragmentTag(FragmentTags::PerishableFragment);
		// Perishables default to auto-start since they decay from the moment they exist
		bAutoStart = true;
	}

	/** What happens when freshness reaches zero */
	UPROPERTY(EditAnywhere, Category = "Perishable")
	EInv_SpoilBehavior SpoilBehavior = EInv_SpoilBehavior::MarkSpoiled;

	/** Item type to convert to when spoiled (if SpoilBehavior == ConvertToSpoiled) */
	UPROPERTY(EditAnywhere, Category = "Perishable", meta = (EditCondition = "SpoilBehavior == EInv_SpoilBehavior::ConvertToSpoiled"))
	FGameplayTag SpoiledItemType;

	virtual UInv_DynamicFragment* ManifestDynamic(UInv_InventoryItem* Item) const override;
};

