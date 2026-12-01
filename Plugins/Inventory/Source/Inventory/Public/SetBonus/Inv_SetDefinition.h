#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "Inv_SetDefinition.generated.h"

// Forward declarations
struct FInv_AttributeModifierFragment;
struct FInv_AbilityGrantFragment;

/**
 * Threshold bonus tier for set bonuses.
 * Activated when the required number of set pieces are equipped.
 */
USTRUCT(BlueprintType)
struct INVENTORY_API FInv_SetThresholdBonus
{
	GENERATED_BODY()

	/** Number of set pieces required to activate this bonus tier */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Set", meta = (ClampMin = "2"))
	int32 RequiredPieces = 2;

	/** Display description for the bonus (shown in UI) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Set")
	FText BonusDescription;

	/** Attribute modifiers applied when this tier is active */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Set")
	TArray<FInv_AttributeModifierFragment> AttributeModifiers;

	/** Abilities granted when this tier is active */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Set")
	TArray<FInv_AbilityGrantFragment> AbilityGrants;
};

/**
 * Equipment Set Definition Data Asset.
 * Defines a complete equipment set with member items and threshold bonuses.
 *
 * Example: "Dragon Slayer Set" with helmet, chest, gloves, legs, boots
 * - 2 pieces: +10% Fire Resistance
 * - 4 pieces: +25% Fire Resistance, +Fire Shield Ability
 * - 5 pieces: +50% Fire Resistance, +Dragon Bane passive
 */
UCLASS(BlueprintType)
class INVENTORY_API UInv_SetDefinition : public UDataAsset
{
	GENERATED_BODY()

public:
	// === Set Identity ===

	/** Unique gameplay tag identifying this set */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Set", meta = (Categories = "Inventory.Set"))
	FGameplayTag SetTag;

	/** Display name for the set */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Set")
	FText SetName;

	/** Set description/lore */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Set", meta = (MultiLine))
	FText SetDescription;

	/** Optional set icon for UI display */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Set")
	TObjectPtr<UTexture2D> SetIcon;

	// === Set Membership ===

	/** Item type tags that belong to this set (e.g., Inventory.Item.Armor.DragonHelmet) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Set", meta = (Categories = "Inventory.Item"))
	TArray<FGameplayTag> MemberItemTags;

	// === Set Bonuses ===

	/** Threshold bonuses activated at different piece counts (sorted by RequiredPieces) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Set")
	TArray<FInv_SetThresholdBonus> ThresholdBonuses;

	// === Accessors ===

	/** Get total number of pieces in this set */
	UFUNCTION(BlueprintPure, Category = "Set")
	int32 GetTotalPieces() const { return MemberItemTags.Num(); }

	/** Get the bonus data for a given piece count (returns highest qualifying tier). C++ only. */
	const FInv_SetThresholdBonus* GetBonusForPieceCount(int32 Count) const;

	/** Check if an item type tag belongs to this set */
	UFUNCTION(BlueprintPure, Category = "Set")
	bool ContainsItemTag(const FGameplayTag& ItemTag) const;

	/** Get the highest threshold that is active for a piece count */
	UFUNCTION(BlueprintPure, Category = "Set")
	int32 GetActiveThreshold(int32 EquippedCount) const;

	/** Get all thresholds available in this set */
	UFUNCTION(BlueprintPure, Category = "Set")
	TArray<int32> GetAllThresholds() const;
};
