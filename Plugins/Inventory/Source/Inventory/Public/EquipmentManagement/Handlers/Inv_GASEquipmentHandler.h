#pragma once

#include "CoreMinimal.h"
#include "Inv_EquipmentHandler.h"
#include "GameplayTagContainer.h"
#include "Inv_GASEquipmentHandler.generated.h"

// Forward declarations
class UInv_EffectMediator;
class UInv_SetDefinition;
class UAbilitySystemComponent;
struct FInv_EquipmentPayload;

/**
 * Delegate for set bonus threshold changes.
 * Broadcast when equipped set piece count crosses a bonus threshold.
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(
	FOnGASSetBonusChanged,
	UInv_SetDefinition*, SetDef,
	int32, OldThreshold,
	int32, NewThreshold
);

/**
 * GAS-Integrated Equipment Handler
 *
 * Provides Gameplay Ability System integration for equipment:
 * - Delegates attribute effects to EffectMediator for compaction
 * - Grants/removes abilities on equip/unequip
 * - Tracks set piece counts and manages set bonuses
 * - Implements attribute modification pipeline (Level, Quality, Scaling, Rune)
 *
 * Usage:
 * - Add to EquipmentComponent via EquipmentHandler UPROPERTY
 * - Select "GASEquipmentHandler" in the editor dropdown
 * - Handler will automatically find and use the owner's ASC
 */
UCLASS(BlueprintType, meta = (DisplayName = "GAS Equipment Handler"))
class INVENTORY_API UInv_GASEquipmentHandler : public UInv_EquipmentHandler
{
	GENERATED_BODY()

public:
	UInv_GASEquipmentHandler();

	// ============================================
	// Lifecycle (from UInv_EquipmentHandler)
	// ============================================

	virtual void Initialize(UInv_EquipmentComponent* OwningComponent) override;
	virtual void Deinitialize() override;

	// ============================================
	// Equipment Events (from UInv_EquipmentHandler)
	// ============================================

	virtual void OnItemEquippedToSlot(UInv_InventoryItem* Item, const FInv_EquipSlotKey& SlotKey, const FInv_EquipmentFragment* Fragment) override;
	virtual void OnItemUnequippedFromSlot(UInv_InventoryItem* Item, const FInv_EquipSlotKey& SlotKey, const FInv_EquipmentFragment* Fragment) override;

	// ============================================
	// Attribute Modification Pipeline
	// ============================================

	/**
	 * Calculate the final attribute value after applying all modifiers.
	 * Pipeline order: Base → Level → Quality → Scaling → Rune
	 *
	 * @param Manifest The item manifest containing all fragments
	 * @param BaseModifier The base attribute modifier to process
	 * @param ASC The ability system component (for reading source attributes)
	 * @return The final calculated value
	 */
	virtual float CalculateFinalAttributeValue(
		const FInv_ItemManifest& Manifest,
		const FInv_AttributeModifierFragment& BaseModifier,
		UAbilitySystemComponent* ASC) const override;

	// ============================================
	// GAS Accessors
	// ============================================

	/** Get the effect mediator for direct manipulation if needed */
	UFUNCTION(BlueprintPure, Category = "GAS|Equipment")
	UInv_EffectMediator* GetEffectMediator() const { return EffectMediator; }

	/** Get the cached ASC */
	UFUNCTION(BlueprintPure, Category = "GAS|Equipment")
	UAbilitySystemComponent* GetAbilitySystemComponent() const { return CachedASC.Get(); }

	// ============================================
	// Set Bonus Queries
	// ============================================

	/** Get the number of equipped pieces for a specific set */
	UFUNCTION(BlueprintPure, Category = "GAS|SetBonus")
	int32 GetEquippedPieceCount(const FGameplayTag& SetTag) const;

	/** Check if a specific set threshold is currently active */
	UFUNCTION(BlueprintPure, Category = "GAS|SetBonus")
	bool IsSetThresholdActive(const FGameplayTag& SetTag, int32 Threshold) const;

	/** Get all active set tags */
	UFUNCTION(BlueprintPure, Category = "GAS|SetBonus")
	TArray<FGameplayTag> GetActiveSetTags() const;

	// ============================================
	// Delegates
	// ============================================

	/** Broadcast when set bonus threshold changes */
	UPROPERTY(BlueprintAssignable, Category = "GAS|SetBonus")
	FOnGASSetBonusChanged OnSetBonusChanged;

private:
	// ============================================
	// Initialization
	// ============================================

	/** Initialize the effect mediator with the owner's ASC */
	void InitializeMediator();

	/** Find and cache the ASC from owner */
	UAbilitySystemComponent* FindASC() const;

	// ============================================
	// Effect Management
	// ============================================

	/**
	 * Create an equipment payload from the fragment.
	 * @param Fragment The equipment fragment data
	 * @param SlotTag The equipment slot tag
	 * @return Payload ready for mediator
	 */
	FInv_EquipmentPayload CreatePayload(
		const FInv_EquipmentFragment& Fragment,
		const FGameplayTag& SlotTag) const;

	// ============================================
	// Set Bonus Management
	// ============================================

	/**
	 * Update set piece count after equipment change.
	 * @param SetTag The set being updated
	 * @param Delta Change in piece count (+1 for equip, -1 for unequip)
	 */
	void UpdateSetPieceCount(const FGameplayTag& SetTag, int32 Delta);

	/**
	 * Handle set threshold changes.
	 * @param SetDef The set definition
	 * @param OldThreshold Previous active threshold (0 if none)
	 * @param NewThreshold New active threshold (0 if none)
	 */
	void OnSetThresholdChanged(UInv_SetDefinition* SetDef, int32 OldThreshold, int32 NewThreshold);

	/**
	 * Process set membership for an item being equipped.
	 * @param Item The item being equipped
	 */
	void ProcessSetMembershipEquip(UInv_InventoryItem* Item);

	/**
	 * Process set membership for an item being unequipped.
	 * @param Item The item being unequipped
	 */
	void ProcessSetMembershipUnequip(UInv_InventoryItem* Item);

	// ============================================
	// Data
	// ============================================

	/** Effect mediator handles effect compaction and application */
	UPROPERTY()
	TObjectPtr<UInv_EffectMediator> EffectMediator;

	/** Cached reference to the owner's ASC */
	UPROPERTY()
	TWeakObjectPtr<UAbilitySystemComponent> CachedASC;

	/** Track equipped piece counts per set */
	UPROPERTY()
	TMap<FGameplayTag, int32> EquippedSetPieceCounts;

	/** Track currently active threshold per set */
	UPROPERTY()
	TMap<FGameplayTag, int32> ActiveSetThresholds;

	/** Cache of loaded set definitions for performance */
	UPROPERTY()
	TMap<FGameplayTag, TObjectPtr<UInv_SetDefinition>> LoadedSetDefinitions;
};
