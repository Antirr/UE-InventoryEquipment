#pragma once

#include "CoreMinimal.h"
#include "UObject/NoExportTypes.h"
#include "EquipmentManagement/Inv_EquipmentTypes.h"

#include "Inv_EquipmentHandler.generated.h"

// Forward declarations
class UInv_EquipmentComponent;
class UInv_InventoryItem;
class UAbilitySystemComponent;
struct FInv_EquipmentFragment;
struct FInv_ItemManifest;
struct FInv_AttributeModifierFragment;

/**
 * Abstract base class for equipment handlers.
 * Implements strategy pattern for different equipment effect systems (GAS, custom, etc.)
 *
 * Usage:
 * - Add as an Instanced UPROPERTY to EquipmentComponent
 * - Select handler type in editor dropdown (Mover-style)
 * - Handler receives callbacks for equip/unequip events
 *
 * Handler Responsibilities:
 * - Apply effects when items are equipped (attributes, abilities)
 * - Remove effects when items are unequipped
 * - Implement attribute modification pipeline (Level, Quality, Scaling, etc.)
 */
UCLASS(Abstract, Blueprintable, EditInlineNew, DefaultToInstanced, CollapseCategories)
class INVENTORY_API UInv_EquipmentHandler : public UObject
{
	GENERATED_BODY()

public:
	UInv_EquipmentHandler();

	// ============================================
	// Lifecycle
	// ============================================

	/**
	 * Initialize the handler with its owning component.
	 * Called by EquipmentComponent during BeginPlay.
	 * @param OwningComponent The equipment component that owns this handler
	 */
	virtual void Initialize(UInv_EquipmentComponent* OwningComponent);

	/**
	 * Clean up the handler before destruction.
	 * Called by EquipmentComponent during EndPlay.
	 */
	virtual void Deinitialize();

	/**
	 * Check if the handler is initialized and ready.
	 * @return True if initialized
	 */
	UFUNCTION(BlueprintPure, Category = "Equipment|Handler")
	bool IsInitialized() const { return OwnerComponent.IsValid(); }

	// ============================================
	// Equipment Events
	// ============================================

	/**
	 * Called when an item is equipped to a slot.
	 * Override to apply effects (attributes, abilities, etc.)
	 * @param Item The inventory item being equipped
	 * @param SlotKey The slot the item is equipped to
	 * @param Fragment The equipment fragment from the item (may be nullptr)
	 */
	virtual void OnItemEquippedToSlot(UInv_InventoryItem* Item, const FInv_EquipSlotKey& SlotKey, const FInv_EquipmentFragment* Fragment);

	/**
	 * Called when an item is unequipped from a slot.
	 * Override to remove effects.
	 * @param Item The inventory item being unequipped
	 * @param SlotKey The slot the item was in
	 * @param Fragment The equipment fragment from the item (may be nullptr)
	 */
	virtual void OnItemUnequippedFromSlot(UInv_InventoryItem* Item, const FInv_EquipSlotKey& SlotKey, const FInv_EquipmentFragment* Fragment);

	// ============================================
	// Attribute Modification Pipeline
	// ============================================

	/**
	 * Calculate the final attribute value after applying all modifiers.
	 * Pipeline order: Base → Level → Quality → Scaling → Rune
	 *
	 * Override in derived handlers to customize the pipeline.
	 *
	 * @param Manifest The item manifest containing all fragments
	 * @param BaseModifier The base attribute modifier to process
	 * @param ASC The ability system component (for reading source attributes)
	 * @return The final calculated value
	 */
	virtual float CalculateFinalAttributeValue(
		const FInv_ItemManifest& Manifest,
		const FInv_AttributeModifierFragment& BaseModifier,
		UAbilitySystemComponent* ASC) const;

protected:
	// ============================================
	// Owner Access
	// ============================================

	/** Get the owning equipment component */
	UFUNCTION(BlueprintPure, Category = "Equipment|Handler")
	UInv_EquipmentComponent* GetOwnerComponent() const { return OwnerComponent.Get(); }

	/** Get the owning actor */
	AActor* GetOwningActor() const;

private:
	/** Weak reference to owning equipment component */
	UPROPERTY()
	TWeakObjectPtr<UInv_EquipmentComponent> OwnerComponent;
};
