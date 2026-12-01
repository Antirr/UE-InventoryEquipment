#pragma once

#include "CoreMinimal.h"
#include "UObject/NoExportTypes.h"
#include "AttributeSet.h"
#include "GameplayEffectTypes.h"
#include "GameplayTagContainer.h"
#include "Abilities/GameplayAbilityTypes.h"
#include "Inv_EffectMediator.generated.h"

// Forward declarations
struct FInv_AttributeModifierFragment;
struct FInv_AbilityGrantFragment;
class UAbilitySystemComponent;
class UGameplayEffect;

/**
 * Compacted modifier for efficient GameplayEffect creation.
 * Combines multiple modifiers targeting the same attribute with same operation.
 */
USTRUCT()
struct INVENTORY_API FInv_CompactedModifier
{
	GENERATED_BODY()

	/** Target attribute */
	UPROPERTY()
	FGameplayAttribute Attribute;

	/** Modifier operation type */
	UPROPERTY()
	TEnumAsByte<EGameplayModOp::Type> ModifierOp = EGameplayModOp::Additive;

	/** Total compacted magnitude */
	UPROPERTY()
	float TotalMagnitude = 0.f;

	/** Get unique key for this modifier (Attribute + Op) */
	uint32 GetKey() const;
};

/**
 * Payload sent to mediator when equipment changes.
 * Contains all effect data from an equipment slot.
 */
USTRUCT()
struct INVENTORY_API FInv_EquipmentPayload
{
	GENERATED_BODY()

	/** Equipment slot tag (e.g., Equipment.Slot.MainHand) */
	UPROPERTY()
	FGameplayTag SlotTag;

	/** Effect category for grouping (Weapon, Armor, SetBonus, Item) */
	UPROPERTY()
	FGameplayTag EffectCategory;

	/** Attribute modifiers from this slot */
	UPROPERTY()
	TArray<FInv_AttributeModifierFragment> AttributeModifiers;

	/** Ability grants from this slot */
	UPROPERTY()
	TArray<FInv_AbilityGrantFragment> AbilityGrants;
};

/**
 * Effect Mediator - Manages GameplayEffect creation and compaction for equipment.
 *
 * Responsibilities:
 * - Receives equipment payloads from GASEquipmentComponent
 * - Compacts modifiers by Attribute+Operation for efficiency
 * - Creates and manages 4 category-based infinite GameplayEffects:
 *   - Weapon (MainHand, OffHand)
 *   - Armor (Head, Chest, Hands, Legs, Feet, Amulet)
 *   - SetBonus (Set bonus effects)
 *   - Item (Passive inventory effects)
 * - Manages ability grants/removals per slot
 *
 * Slot to Category Mapping:
 * - MainHand, OffHand -> EffectCategory.Weapon
 * - Head, Chest, Hands, Legs, Feet, Amulet -> EffectCategory.Armor
 * - Set thresholds -> EffectCategory.SetBonus
 * - Inventory passives -> EffectCategory.Item
 */
UCLASS(BlueprintType)
class INVENTORY_API UInv_EffectMediator : public UObject
{
	GENERATED_BODY()

public:
	/** Initialize mediator with owning ASC */
	void Initialize(UAbilitySystemComponent* InASC);

	/** Check if mediator is initialized and ready */
	UFUNCTION(BlueprintPure, Category = "Effects")
	bool IsInitialized() const { return OwningASC.IsValid(); }

	// === Equipment Effect Management ===

	/**
	 * Receive equipment payload and rebuild category effect.
	 * @param Payload The equipment data from a slot
	 */
	void ReceivePayload(const FInv_EquipmentPayload& Payload);

	/**
	 * Remove equipment payload and rebuild category effect.
	 * @param SlotTag The slot being unequipped
	 */
	void RemovePayload(const FGameplayTag& SlotTag);

	/**
	 * Rebuild all effects (call on load, respawn, etc.)
	 */
	void RebuildAllEffects();

	/**
	 * Clear all effects and payloads.
	 */
	void ClearAllEffects();

	// === Consumable Effect Management ===

	/**
	 * Apply instant consumable effects (one-shot, not persistent).
	 * Creates an instant GameplayEffect and applies attribute modifiers.
	 * Abilities granted are permanent unless explicitly removed.
	 *
	 * @param Modifiers Attribute modifiers to apply instantly
	 * @param Abilities Abilities to grant permanently
	 * @return True if effects were applied successfully
	 */
	UFUNCTION(BlueprintCallable, Category = "Effects")
	bool ApplyConsumableEffect(
		const TArray<FInv_AttributeModifierFragment>& Modifiers,
		const TArray<FInv_AbilityGrantFragment>& Abilities);

	// === Set Bonus Effect Management ===

	/**
	 * Apply set bonus modifiers.
	 * @param SetTag The set being activated
	 * @param Modifiers Attribute modifiers for this tier
	 * @param Abilities Abilities to grant for this tier
	 */
	void ApplySetBonus(
		const FGameplayTag& SetTag,
		const TArray<FInv_AttributeModifierFragment>& Modifiers,
		const TArray<FInv_AbilityGrantFragment>& Abilities);

	/**
	 * Remove set bonus effects.
	 * @param SetTag The set being deactivated
	 */
	void RemoveSetBonus(const FGameplayTag& SetTag);

	// === Accessors ===

	/** Get all current payloads */
	const TMap<FGameplayTag, FInv_EquipmentPayload>& GetSlotPayloads() const { return SlotPayloads; }

	/** Get payload for a specific slot */
	const FInv_EquipmentPayload* GetPayloadForSlot(const FGameplayTag& SlotTag) const;

private:
	// === Internal Effect Building ===

	/**
	 * Compact modifiers by Attribute+Operation.
	 * Combines multiple modifiers into single values per attribute/op pair.
	 */
	TArray<FInv_CompactedModifier> CompactModifiers(const TArray<FInv_AttributeModifierFragment>& Modifiers) const;

	/**
	 * Create a GameplayEffect from compacted modifiers.
	 * @param Category The effect category tag (for naming)
	 * @param Mods The compacted modifiers to include
	 * @return The created GameplayEffect (transient)
	 */
	UGameplayEffect* CreateCompactedEffect(
		const FGameplayTag& Category,
		const TArray<FInv_CompactedModifier>& Mods) const;

	/**
	 * Rebuild the effect for a specific category.
	 * Collects all modifiers from slots in that category, compacts, and applies.
	 */
	void RebuildCategoryEffect(const FGameplayTag& Category);

	/**
	 * Get the category from a slot tag using mapping.
	 */
	FGameplayTag GetCategoryFromSlot(const FGameplayTag& SlotTag) const;

	/**
	 * Grant abilities for a slot.
	 */
	void GrantSlotAbilities(const FGameplayTag& SlotTag, const TArray<FInv_AbilityGrantFragment>& Abilities);

	/**
	 * Remove abilities for a slot.
	 */
	void RemoveSlotAbilities(const FGameplayTag& SlotTag);

	// === Data Storage ===

	/** Reference to owning Ability System Component */
	UPROPERTY()
	TWeakObjectPtr<UAbilitySystemComponent> OwningASC;

	/** Current payloads per equipment slot */
	UPROPERTY()
	TMap<FGameplayTag, FInv_EquipmentPayload> SlotPayloads;

	/** Active effect handles per category (Weapon, Armor, SetBonus, Item) */
	TMap<FGameplayTag, FActiveGameplayEffectHandle> CategoryEffectHandles;

	/** Active ability handles per slot */
	TMap<FGameplayTag, TArray<FGameplayAbilitySpecHandle>> SlotAbilityHandles;

	/** Set bonus effect handles (separate from category effects) */
	TMap<FGameplayTag, FActiveGameplayEffectHandle> SetBonusEffectHandles;

	/** Set bonus ability handles */
	TMap<FGameplayTag, TArray<FGameplayAbilitySpecHandle>> SetBonusAbilityHandles;

	/** Static mapping from slot tags to category tags */
	static TMap<FGameplayTag, FGameplayTag> SlotToCategoryMap;
	static bool bSlotToCategoryMapInitialized;
	static void InitializeSlotToCategoryMap();
};
