#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Inv_FragmentTags.h"
#include "StructUtils/InstancedStruct.h"
#include "AttributeSet.h"
#include "GameplayEffect.h"
#include "GameplayEffectTypes.h"
#include "Abilities/GameplayAbility.h"
#include "EquipmentManagement/Inv_EquipmentTypes.h"

#include "Inv_ItemFragment.generated.h"

// Forward declarations
class UAbilitySystemComponent;
class UInv_SetDefinition;
class UInv_AbilityDefinition;
class UCurveFloat;
class UInv_InventoryItem;

/*
USTRUCT(BlueprintType)
struct FInv_Fragment : public FInv_ItemFragment
{
	GENERATED_BODY()

public:
	
private:
	UPROPERTY(EditAnywhere, Category = "Inventory")
};
*/

USTRUCT(BlueprintType, meta = (Hidden))
struct FInv_ItemFragment
{
	GENERATED_BODY()

	// TODO: look up C++ Move constructor, Move Assignment operators, Move Semantics
public:
	FInv_ItemFragment() {}
	FInv_ItemFragment(const FInv_ItemFragment&) = default;
	FInv_ItemFragment& operator=(const FInv_ItemFragment&) = default;
	FInv_ItemFragment(FInv_ItemFragment&&) = default;
	FInv_ItemFragment& operator=(FInv_ItemFragment&&) = default;
	virtual ~FInv_ItemFragment() {}

	FGameplayTag GetFragmentTag() const { return FragmentTag; }
	void SetFragmentTag(FGameplayTag tag) { FragmentTag = tag; }
	virtual void Manifest(struct FInv_ItemManifest& OwningManifest) {}

private:
	UPROPERTY(EditAnywhere, meta=(Categories = "FragmentTags"), Category = "Inventory")
	FGameplayTag FragmentTag = FGameplayTag::EmptyTag;
};

class UInv_CompositeBase;
class UInv_FragmentVM;
class UInv_ItemVM;

USTRUCT(BlueprintType, meta = (Hidden))
struct FInv_InventoryItemFragment : public FInv_ItemFragment
{
	GENERATED_BODY()

public:
	virtual void Assimilate(UInv_CompositeBase* Composite) const;

	/**
	 * Create a fragment ViewModel for this fragment and add it to the ItemVM.
	 * Override in derived fragments to create type-specific VMs.
	 * @param ItemVM The ItemVM to add the fragment VM to
	 * @param Outer The outer object for creating the VM
	 */
	virtual void CreateFragmentVM(UInv_ItemVM* ItemVM, UObject* Outer) const {}

protected:
	bool MatchesWidgetTag(const UInv_CompositeBase* Composite) const;
};

USTRUCT(BlueprintType, meta = (DisplayName = "Grid Fragment"))
struct FInv_GridFragment : public FInv_ItemFragment
{
	GENERATED_BODY()

public:
	FInv_GridFragment()
	{
		SetFragmentTag(FragmentTags::GridFragment);
	}
 	FIntPoint GetGridSize() const { return GridSize; }
	void SetGridSize(FIntPoint NewGridSize) { GridSize = NewGridSize; }

	float GetGridPadding() const { return GridPadding; }
	void SetGridPadding(float gridPadding) { GridPadding = gridPadding; }

private:
	UPROPERTY(EditAnywhere, Category = "Inventory")
	FIntPoint GridSize {1, 1};

	UPROPERTY(EditAnywhere, Category = "Inventory")
	float GridPadding {0.f};
};

USTRUCT(BlueprintType, meta = (DisplayName = "Image Fragment"))
struct FInv_ImageFragment : public FInv_InventoryItemFragment
{
	GENERATED_BODY()

public:
	FInv_ImageFragment()
	{
		SetFragmentTag(FragmentTags::IconFragment);
	}

	UTexture2D* GetIcon() const { return Icon; }
	FVector2D GetIconDimensions() const { return IconDimensions; }
	virtual void Assimilate(UInv_CompositeBase* Composite) const override;
	virtual void CreateFragmentVM(UInv_ItemVM* ItemVM, UObject* Outer) const override;

private:
	UPROPERTY(EditAnywhere, Category = "Inventory")
	TObjectPtr<UTexture2D> Icon {nullptr};

	UPROPERTY(EditAnywhere, Category = "Inventory")
	FVector2D IconDimensions {44.f, 44.f};

	/** Sort priority within the container */
	UPROPERTY(EditAnywhere, Category = "Inventory")
	int32 SortPriority = 0;
};

USTRUCT(BlueprintType, meta = (DisplayName = "Text Fragment"))
struct FInv_TextFragment : public FInv_InventoryItemFragment
{
	GENERATED_BODY()

public:
	FInv_TextFragment()
	{
		SetFragmentTag(FragmentTags::TextFragment);
	}

	FText GetText() const { return FragmentText; }
	void SetText(const FText& NewText) { FragmentText = NewText; }
	virtual void Assimilate(UInv_CompositeBase* Composite) const override;
	virtual void CreateFragmentVM(UInv_ItemVM* ItemVM, UObject* Outer) const override;

private:
	UPROPERTY(EditAnywhere, Category = "Inventory")
	FText FragmentText;

	/** Text style for display */
	UPROPERTY(EditAnywhere, Category = "Inventory")
	uint8 TextStyle = 0; // EInv_TextStyle::Default

	/** Sort priority within the container */
	UPROPERTY(EditAnywhere, Category = "Inventory")
	int32 SortPriority = 0;
};

USTRUCT(BlueprintType, meta = (DisplayName = "Labeled Number Fragment"))
struct FInv_LabeledNumberFragment : public FInv_InventoryItemFragment
{
	GENERATED_BODY()

public:
	FInv_LabeledNumberFragment()
	{
		SetFragmentTag(FragmentTags::TextFragment);
	}

	virtual void Assimilate(UInv_CompositeBase* Composite) const override;
	virtual void Manifest(FInv_ItemManifest& OwningManifest) override;
	virtual void CreateFragmentVM(UInv_ItemVM* ItemVM, UObject* Outer) const override;
	bool bRandomizeOnManifest {true};
	float GetValue() const { return Value; }
	FText GetLabel() const { return Text_Label; }

private:
	UPROPERTY(EditAnywhere, Category = "Inventory")
	FText Text_Label;

	UPROPERTY(VisibleAnywhere, Category = "Inventory")
	float Value {0.f};

	UPROPERTY(EditAnywhere, Category = "Inventory")
	float Min {0.f};
	UPROPERTY(EditAnywhere, Category = "Inventory")
	float Max {0.f};

	UPROPERTY(EditAnywhere, Category = "Inventory")
	bool bCollapseLabel {false};
	UPROPERTY(EditAnywhere, Category = "Inventory")
	bool bCollapseValue {false};

	UPROPERTY(EditAnywhere, Category = "Inventory")
	int32 MinFractionalDigits {1};
	UPROPERTY(EditAnywhere, Category = "Inventory")
	int32 MaxFractionalDigits {1};

	/** Value format for display */
	UPROPERTY(EditAnywhere, Category = "Inventory")
	uint8 ValueFormat = 0; // EInv_ValueFormat::Integer

	/** Optional suffix text (e.g., "kg", "pts") */
	UPROPERTY(EditAnywhere, Category = "Inventory")
	FText Suffix;

	/** Sort priority within the container */
	UPROPERTY(EditAnywhere, Category = "Inventory")
	int32 SortPriority = 0;
};

USTRUCT(BlueprintType, meta = (DisplayName = "Stackable Fragment"))
struct FInv_StackableFragment : public FInv_ItemFragment
{
	GENERATED_BODY()

public:
	FInv_StackableFragment()
	{
		SetFragmentTag(FragmentTags::StackableFragment);
	}

	int32 GetMaxStackSize() const { return MaxStackSize; }
	int32 GetStackSize() const { return StackCount; }
	void SetStackCount(int32 Count) { StackCount = Count; }

private:
	UPROPERTY(EditAnywhere, Category = "Inventory")
	int32 MaxStackSize {1};

	UPROPERTY(EditAnywhere, Category = "Inventory")
	int32 StackCount {1};
};

// ============================================
// GAS Integration Fragments
// ============================================

/**
 * Attribute Modifier Fragment
 * Unified attribute modification for consumables and equipment.
 * Uses GAS built-in types directly for maximum compatibility.
 */
USTRUCT(BlueprintType, meta = (DisplayName = "Attribute Modifier (Static)"))
struct INVENTORY_API FInv_AttributeModifierFragment : public FInv_ItemFragment
{
	GENERATED_BODY()

public:
	FInv_AttributeModifierFragment();

	// === Attribute Configuration ===

	/** Target attribute (uses GAS dropdown) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attribute")
	FGameplayAttribute Attribute;

	/** Modifier operation - uses GAS enum directly */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attribute")
	TEnumAsByte<EGameplayModOp::Type> ModifierOp = EGameplayModOp::Additive;

	/** Base magnitude value */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attribute")
	float Magnitude = 0.f;

	/**
	 * Category tag for this modifier (e.g., ItemAttributeFragment, ItemBuffFragment).
	 * Used by the attribute modification pipeline to determine if scaling applies.
	 * ItemAttributeFragment: Base weapon/armor stats (affected by Scaling)
	 * ItemBuffFragment: Bonus stats (not affected by Scaling)
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attribute", meta = (Categories = "FragmentTags"))
	FGameplayTag ModifierCategory;

	/** Min value for randomization */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attribute", meta = (EditCondition = "bRandomizeOnManifest"))
	float MinMagnitude = 0.f;

	/** Max value for randomization */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attribute", meta = (EditCondition = "bRandomizeOnManifest"))
	float MaxMagnitude = 0.f;

	/** Randomize magnitude between Min and Max on manifest */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attribute")
	bool bRandomizeOnManifest = false;

	/** Use SetByCaller for magnitude instead of direct value */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attribute")
	bool bUseSetByCaller = false;

	/** SetByCaller data tag (required if bUseSetByCaller is true) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attribute", meta = (EditCondition = "bUseSetByCaller"))
	FGameplayTag SetByCallerTag;

	// === Consumable-Specific Configuration ===

	/** Duration policy for consumable effects */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Consumable")
	EGameplayEffectDurationType DurationType = EGameplayEffectDurationType::Instant;

	/** Duration in seconds (for HasDuration type) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Consumable", meta = (EditCondition = "DurationType == EGameplayEffectDurationType::HasDuration", ClampMin = "0.0"))
	float Duration = 0.f;

	/** Period for periodic effects (0 = not periodic) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Consumable", meta = (EditCondition = "DurationType == EGameplayEffectDurationType::HasDuration", ClampMin = "0.0"))
	float Period = 0.f;

	// === Methods ===

	/** Randomize magnitude on manifest if enabled */
	virtual void Manifest(FInv_ItemManifest& OwningManifest) override;

	/** Create effect spec for consumable application */
	FGameplayEffectSpecHandle CreateConsumableSpec(UAbilitySystemComponent* ASC) const;

	/** Get compaction key (Attribute + ModifierOp) for grouping */
	uint32 GetCompactionKey() const;

	/** Check if can compact with another modifier (same attribute and operation) */
	bool CanCompactWith(const FInv_AttributeModifierFragment& Other) const;

	/** Get the final magnitude value (after randomization if applicable) */
	float GetMagnitude() const { return Magnitude; }
};

/**
 * Dynamic Attribute Modifier Fragment
 * Runtime-configurable version with mutable magnitude.
 * Use this for buffs/debuffs that can change at runtime.
 */
USTRUCT(BlueprintType, meta = (DisplayName = "Attribute Modifier (Dynamic)"))
struct INVENTORY_API FInv_DynamicAttributeModifierFragment : public FInv_AttributeModifierFragment
{
	GENERATED_BODY()

public:
	/** Set magnitude at runtime */
	void SetMagnitude(float NewMagnitude) { Magnitude = NewMagnitude; }

	/** Modify magnitude by delta */
	void ModifyMagnitude(float Delta) { Magnitude += Delta; }

	/** Scale magnitude by multiplier */
	void ScaleMagnitude(float Multiplier) { Magnitude *= Multiplier; }
};

/**
 * Ability Grant Fragment
 * Grants abilities when consumed or equipped.
 * References an AbilityDefinition DataAsset for display info and ability class.
 */
USTRUCT(BlueprintType, meta = (DisplayName = "Ability Grant"))
struct INVENTORY_API FInv_AbilityGrantFragment : public FInv_InventoryItemFragment
{
	GENERATED_BODY()

public:
	FInv_AbilityGrantFragment();

	/** Ability definition containing display info and ability class */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability")
	TSoftObjectPtr<UInv_AbilityDefinition> AbilityDefinition;

	/** Ability level when granted (float for flexibility) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability", meta = (ClampMin = "1.0"))
	float AbilityLevel = 1.f;

	/** Input binding tag for ability activation */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability")
	FGameplayTag InputTag;

	/** If true, ability persists after item is consumed (permanent unlock) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Consumable")
	bool bPermanent = false;

	/** Sort priority within the container */
	UPROPERTY(EditAnywhere, Category = "Ability")
	int32 SortPriority = 0;

	// === Accessors ===

	/** Get the loaded ability definition */
	UInv_AbilityDefinition* GetAbilityDefinition() const;

	// === Methods ===

	/** Grant ability to ASC, returns handle for removal */
	FGameplayAbilitySpecHandle GrantTo(UAbilitySystemComponent* ASC) const;

	/** Remove ability from ASC using previously stored handle */
	static void RemoveFrom(UAbilitySystemComponent* ASC, const FGameplayAbilitySpecHandle& Handle);

	/** Create fragment ViewModel for UI display */
	virtual void CreateFragmentVM(UInv_ItemVM* ItemVM, UObject* Outer) const override;
};

class APlayerCharacter;

USTRUCT(meta = (Hidden))
struct FInv_ConsumableModifierFragment : public FInv_LabeledNumberFragment
{
	GENERATED_BODY()
	
public:
	FInv_ConsumableModifierFragment()
	{
		SetFragmentTag(FragmentTags::ConsumableFragment);
	}
	
	virtual void OnConsume(APlayerController* PC) {}
};

USTRUCT(BlueprintType, meta = (DisplayName = "Consumable Fragment"))
struct FInv_ConsumableFragment : public FInv_InventoryItemFragment
{
	GENERATED_BODY()

public:
	FInv_ConsumableFragment()
	{
		SetFragmentTag(FragmentTags::ConsumableFragment);
	}

	virtual void OnConsume(APlayerController* PC);
	virtual void Assimilate(UInv_CompositeBase* Composite) const override;
	virtual void Manifest(FInv_ItemManifest& OwningManifest) override;
	virtual void CreateFragmentVM(UInv_ItemVM* ItemVM, UObject* Outer) const override;

	/** Get attribute modifiers for GAS integration */
	const TArray<TInstancedStruct<FInv_AttributeModifierFragment>>& GetAttributeModifiers() const { return AttributeModifiers; }

	/** Get ability grants for GAS integration */
	const TArray<FInv_AbilityGrantFragment>& GetAbilityGrants() const { return AbilityGrants; }

private:
	/** Attribute modifiers applied on consume (GAS integration) - supports Static and Dynamic types */
	UPROPERTY(EditAnywhere, Category = "Effects")
	TArray<TInstancedStruct<FInv_AttributeModifierFragment>> AttributeModifiers;

	/** Abilities granted on consume (GAS integration) */
	UPROPERTY(EditAnywhere, Category = "Effects")
	TArray<FInv_AbilityGrantFragment> AbilityGrants;

	/** DEPRECATED - Legacy modifier array, use AttributeModifiers/AbilityGrants instead */
	UPROPERTY()
	TArray<TInstancedStruct<FInv_ConsumableModifierFragment>> ConsumeModifiers_DEPRECATED;
};

USTRUCT(BlueprintType, meta = (DisplayName = "Gameplay Effect Modifier"))
struct FInv_GameplayEffectFragment : public FInv_ConsumableModifierFragment
{
	GENERATED_BODY()
	
public:
	virtual void OnConsume(APlayerController* PC) override;

private:
	UPROPERTY(EditAnywhere, Category = "Inventory")
	FGameplayTag AttributeTag {FGameplayTag()};
};

USTRUCT(BlueprintType, meta = (DisplayName = "Give Ability Modifier"))
struct FInv_GiveAbilityFragment : public FInv_ConsumableModifierFragment
{
	GENERATED_BODY()
	
public:
	virtual void OnConsume(APlayerController* PC) override;

private:
	UPROPERTY(EditAnywhere, meta=(Categories = "Inventory.Ability"), Category = "Inventory")
	FGameplayTag AbilityTag {FGameplayTag()};
};

USTRUCT(meta = (Hidden))
struct FInv_EquipModifierFragment : public FInv_LabeledNumberFragment
{
	GENERATED_BODY()
	
public:
	FInv_EquipModifierFragment()
	{
		SetFragmentTag(FragmentTags::EquipmentFragment);
	}
	
	virtual void OnEquip(APlayerController* PC) {}
	virtual void OnUnequip(APlayerController* PC) {}
};

class AInv_EquipActor;

USTRUCT(BlueprintType, meta = (DisplayName = "Equipment Fragment"))
struct FInv_EquipmentFragment : public FInv_InventoryItemFragment
{
	GENERATED_BODY()

public:
	FInv_EquipmentFragment()
	{
		SetFragmentTag(FragmentTags::EquipmentFragment);
	}

	void OnEquip(APlayerController* PC);
	void OnUnequip(APlayerController* PC);
	bool bEquipped {false};
	AInv_EquipActor* SpawnAttachedActor(USkeletalMeshComponent* AttachMesh) const;
	void DestroyAttachedActor() const;
	FGameplayTag GetEffectCategory() const { return EffectCategory; }
	void SetEquippedActor(AInv_EquipActor* EquippedActor);

	virtual void Assimilate(UInv_CompositeBase* Composite) const override;
	virtual void Manifest(FInv_ItemManifest& OwningManifest) override;
	virtual void CreateFragmentVM(UInv_ItemVM* ItemVM, UObject* Outer) const override;

	/** Get attribute modifiers for GAS integration */
	const TArray<TInstancedStruct<FInv_AttributeModifierFragment>>& GetAttributeModifiers() const { return AttributeModifiers; }

	/** Get ability grants for GAS integration */
	const TArray<FInv_AbilityGrantFragment>& GetAbilityGrants() const { return AbilityGrants; }

	// ============================================
	// Slot Tracking (Runtime)
	// ============================================

	/**
	 * Set the slot this item is equipped in.
	 * @param SlotKey The slot key (EquipmentType + SlotIndex)
	 */
	void SetEquippedSlot(const FInv_EquipSlotKey& SlotKey);

	/**
	 * Clear the equipped slot (call when unequipping).
	 */
	void ClearEquippedSlot();

	/**
	 * Get the slot key this item is equipped in.
	 * @return The slot key, or invalid key if not equipped
	 */
	const FInv_EquipSlotKey& GetEquippedSlotKey() const { return EquippedSlotKey; }

	/**
	 * Get the mesh type for this equipment.
	 * Determines whether to spawn a weapon actor or merge mesh on character.
	 * @return The mesh type enum value
	 */
	EInv_EquipmentMeshType GetMeshType() const { return MeshType; }

	/**
	 * Set the mesh type for this equipment.
	 * @param InMeshType The mesh type enum value
	 */
	void SetMeshType(EInv_EquipmentMeshType InMeshType) { MeshType = InMeshType; }

	/**
	 * Check if this equipment uses a spawned actor (static or skeletal mesh).
	 * @return True if uses actor, false if mesh merge or none
	 */
	bool UsesSpawnedActor() const
	{
		return MeshType == EInv_EquipmentMeshType::StaticMesh ||
			   MeshType == EInv_EquipmentMeshType::SkeletalMesh;
	}

	/**
	 * Get the socket name for attachment.
	 * @return The socket name
	 */
	FName GetSocketAttachPoint() const { return SocketAttachPoint; }

private:
	// === Effect Data (GAS Integration) ===

	/** Attribute modifiers applied when equipped - supports Static and Dynamic types */
	UPROPERTY(EditAnywhere, Category = "Effects")
	TArray<TInstancedStruct<FInv_AttributeModifierFragment>> AttributeModifiers;

	/** Abilities granted when equipped */
	UPROPERTY(EditAnywhere, Category = "Effects")
	TArray<FInv_AbilityGrantFragment> AbilityGrants;

	/** Effect category for grouping (Weapon, Armor, Item) */
	UPROPERTY(EditAnywhere, Category = "Effects", meta = (Categories = "Inventory.EffectCategory"))
	FGameplayTag EffectCategory;

	// === Equipment Configuration ===

	UPROPERTY(EditAnywhere, Category = "Equipment")
	TSubclassOf<AInv_EquipActor> EquipActorClass {nullptr};

	TWeakObjectPtr<AInv_EquipActor> EquipActor = nullptr;

	UPROPERTY(EditAnywhere, Category = "Equipment")
	FName SocketAttachPoint {NAME_None};

	// === Slot Tracking (Runtime) ===

	/** Track which slot this item is equipped in (set at runtime) */
	FInv_EquipSlotKey EquippedSlotKey;

	/**
	 * How this equipment is visually represented.
	 * - StaticMesh: Spawn static mesh weapon actor (swords, shields)
	 * - SkeletalMesh: Spawn skeletal mesh weapon actor (animated bows)
	 * - MeshMerge: Merge mesh onto character (armor pieces)
	 * - None: No visual representation (rings, amulets)
	 */
	UPROPERTY(EditAnywhere, Category = "Equipment")
	EInv_EquipmentMeshType MeshType = EInv_EquipmentMeshType::None;

	/** DEPRECATED - Legacy modifier array, use AttributeModifiers/AbilityGrants instead */
	UPROPERTY()
	TArray<TInstancedStruct<FInv_EquipModifierFragment>> EquipModifiers_DEPRECATED;
};

USTRUCT(meta = (DisplayName = "Strength Modifier"))
struct FInv_StrengthModifierFragment : public FInv_EquipModifierFragment
{
	GENERATED_BODY()

public:
	virtual void OnEquip(APlayerController* PC) override;
	virtual void OnUnequip(APlayerController* PC) override;

private:
};

class UStaticMesh;
class USkeletalMesh;
class UAnimationAsset;

/**
 * Unified mesh fragment for item visual representation.
 * Used by both ItemWorldActor (world pickups) and EquipActor (equipped items).
 * Derived classes specify the mesh type (static or skeletal).
 */
USTRUCT(BlueprintType, meta = (Hidden))
struct INVENTORY_API FInv_MeshFragment : public FInv_ItemFragment
{
	GENERATED_BODY()

public:
	FInv_MeshFragment()
	{
		SetFragmentTag(FragmentTags::MeshFragment);
	}

	/** Transform offset applied to the mesh component */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mesh")
	FTransform MeshOffset = FTransform::Identity;

	/** Scale multiplier for the mesh */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mesh")
	FVector MeshScale = FVector::OneVector;

	/** Collision profile name for world pickups (e.g., "Item", "OverlapAllDynamic") */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mesh|Pickup")
	FName CollisionProfileName = TEXT("OverlapAllDynamic");

	/** If true, enable physics simulation on world pickups */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mesh|Pickup")
	bool bSimulatePhysics = false;

	/** Check if this fragment uses a static mesh */
	virtual bool UsesStaticMesh() const { return false; }

	/** Check if this fragment uses a skeletal mesh */
	virtual bool UsesSkeletalMesh() const { return false; }

	/** Get static mesh (override in derived) */
	virtual UStaticMesh* GetStaticMesh() const { return nullptr; }

	/** Get skeletal mesh (override in derived) */
	virtual USkeletalMesh* GetSkeletalMesh() const { return nullptr; }

	/** Get idle animation (override in derived) */
	virtual UAnimationAsset* GetIdleAnimation() const { return nullptr; }

	/** Set the PickupActorClass on the manifest based on mesh type */
	virtual void Manifest(FInv_ItemManifest& OwningManifest) override;
};

/**
 * Static mesh fragment for item representation.
 * Used by ItemWorldActorStatic and EquipActorStatic.
 */
USTRUCT(BlueprintType, meta = (DisplayName = "Mesh Fragment (Static)"))
struct INVENTORY_API FInv_StaticMeshFragment : public FInv_MeshFragment
{
	GENERATED_BODY()

public:
	/** Static mesh for visual representation */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mesh")
	TSoftObjectPtr<UStaticMesh> StaticMesh;

	virtual bool UsesStaticMesh() const override { return !StaticMesh.IsNull(); }
	virtual UStaticMesh* GetStaticMesh() const override { return StaticMesh.LoadSynchronous(); }
};

/**
 * Skeletal mesh fragment for item representation.
 * Used by ItemWorldActorSkeletal and EquipActorSkeletal.
 */
USTRUCT(BlueprintType, meta = (DisplayName = "Mesh Fragment (Skeletal)"))
struct INVENTORY_API FInv_SkeletalMeshFragment : public FInv_MeshFragment
{
	GENERATED_BODY()

public:
	/** Skeletal mesh for visual representation */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mesh")
	TSoftObjectPtr<USkeletalMesh> SkeletalMesh;

	/** Optional idle animation */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mesh")
	TSoftObjectPtr<UAnimationAsset> IdleAnimation;

	virtual bool UsesSkeletalMesh() const override { return !SkeletalMesh.IsNull(); }
	virtual USkeletalMesh* GetSkeletalMesh() const override { return SkeletalMesh.LoadSynchronous(); }
	virtual UAnimationAsset* GetIdleAnimation() const override { return IdleAnimation.LoadSynchronous(); }
};


// ============================================
// Set Bonus Fragment
// ============================================

/**
 * Set Membership Fragment
 * Marks an item as part of an equipment set.
 * Used for tracking set bonuses when multiple pieces are equipped.
 */
USTRUCT(BlueprintType, meta = (DisplayName = "Set Membership"))
struct INVENTORY_API FInv_SetMembershipFragment : public FInv_InventoryItemFragment
{
	GENERATED_BODY()

public:
	FInv_SetMembershipFragment();

	/** Reference to the set definition this item belongs to */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Set")
	TSoftObjectPtr<UInv_SetDefinition> SetDefinition;

	/** Display name for this piece (e.g., "Dragon Helmet") */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Set")
	FText PieceName;

	/** Sort priority within the container */
	UPROPERTY(EditAnywhere, Category = "Set")
	int32 SortPriority = 0;

	// === Methods ===

	/** Get the set tag from the loaded definition */
	FGameplayTag GetSetTag() const;

	/** Get the loaded set definition (loads if not already loaded) */
	UInv_SetDefinition* GetLoadedSetDefinition() const;

	/** Create fragment ViewModel for UI display */
	virtual void CreateFragmentVM(UInv_ItemVM* ItemVM, UObject* Outer) const override;

	/** Assimilate to composite widgets */
	virtual void Assimilate(UInv_CompositeBase* Composite) const override;
};

// ============================================
// Item Progression Fragments
// ============================================

/**
 * Level Fragment
 * Represents an item's level for progression systems.
 * Inherits from FInv_LabeledNumberFragment for UI display (shows "Level: X" or "Lv. X").
 * Used in the attribute modification pipeline (Base → Level → Quality → Scaling → Rune).
 */
USTRUCT(BlueprintType, meta = (DisplayName = "Level Fragment"))
struct INVENTORY_API FInv_LevelFragment : public FInv_LabeledNumberFragment
{
	GENERATED_BODY()

public:
	FInv_LevelFragment()
	{
		// Tag set via default value to avoid static init issues
	}

	/** Get the item level as an integer */
	int32 GetItemLevel() const { return FMath::RoundToInt32(GetValue()); }
};

/**
 * Reusable text display format options for fragment UI display.
 * Used by QualityFragment and other fragments that show labeled text.
 */
UENUM(BlueprintType)
enum class EInv_TextDisplayFormat : uint8
{
	/** Display as "Label: Value" (e.g., "Quality: Superior") */
	LabeledText,
	/** Display as just the value (e.g., "Superior") */
	TextOnly,
	/** Display as "Label: X%" (e.g., "Quality: 120%") */
	LabeledPercentage,
	/** Display as just the percentage (e.g., "120%") */
	PercentageOnly
};

/**
 * Item quality grades.
 * Maps to multipliers configured in DeveloperSettings->QualityMultipliers.
 */
UENUM(BlueprintType)
enum class EInv_ItemQuality : uint8
{
	Poor = 0,        // 0.7x - below average quality
	Normal = 1,      // 1.0x - standard quality
	Fine = 2,        // 1.1x - slightly above average
	Superior = 3,    // 1.2x - good quality
	Exceptional = 4, // 1.35x - excellent quality
	Masterwork = 5,  // 1.5x - master crafted
	Perfect = 6      // 1.75x - flawless quality
};

/**
 * Quality Fragment
 * Represents item quality using an enum grade system.
 * Multipliers are configured in DeveloperSettings->QualityMultipliers.
 */
USTRUCT(BlueprintType, meta = (DisplayName = "Quality Fragment"))
struct INVENTORY_API FInv_QualityFragment : public FInv_InventoryItemFragment
{
	GENERATED_BODY()

public:
	FInv_QualityFragment()
	{
		SetFragmentTag(FragmentTags::QualityFragment);
	}

	/** The quality grade for this item */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quality")
	EInv_ItemQuality Quality = EInv_ItemQuality::Normal;

	/** If true, randomize quality during manifest */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quality")
	bool bRandomizeOnManifest = false;

	/** Minimum quality for randomization (inclusive) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quality", meta = (EditCondition = "bRandomizeOnManifest"))
	EInv_ItemQuality MinQuality = EInv_ItemQuality::Poor;

	/** Maximum quality for randomization (inclusive) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quality", meta = (EditCondition = "bRandomizeOnManifest"))
	EInv_ItemQuality MaxQuality = EInv_ItemQuality::Perfect;

	/** How the quality should be displayed in the UI */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quality|Display")
	EInv_TextDisplayFormat DisplayFormat = EInv_TextDisplayFormat::LabeledText;

	/** Sort priority within the container */
	UPROPERTY(EditAnywhere, Category = "Quality")
	int32 SortPriority = 0;

	/**
	 * Get quality multiplier from DeveloperSettings.
	 * @return The multiplier for this quality grade
	 */
	float GetQualityMultiplier() const;

	/**
	 * Get display text for the quality grade.
	 * @return Human-readable quality name (e.g., "Superior", "Masterwork")
	 */
	FText GetQualityDisplayText() const;

	/**
	 * Get display text for a specific quality grade (static helper).
	 */
	static FText GetQualityDisplayText(EInv_ItemQuality InQuality);

	virtual void Manifest(FInv_ItemManifest& OwningManifest) override;
	virtual void CreateFragmentVM(UInv_ItemVM* ItemVM, UObject* Outer) const override;
};

/**
 * Rarity Fragment
 * Represents item rarity using GameplayTags (e.g., Inventory.Item.Rarity.Common).
 * Colors and multipliers are configured in DeveloperSettings.
 * Used for both display (coloring item names, borders) and attribute pipeline.
 */
USTRUCT(BlueprintType, meta = (DisplayName = "Rarity Fragment"))
struct INVENTORY_API FInv_RarityFragment : public FInv_InventoryItemFragment
{
	GENERATED_BODY()

public:
	FInv_RarityFragment()
	{
		SetFragmentTag(FragmentTags::RarityFragment);
	}

	/**
	 * The rarity tag for this item.
	 * Configure in DeveloperSettings->RarityColors for colors.
	 * Configure in DeveloperSettings->RarityMultipliers for attribute modifiers.
	 * Example: Inventory.Item.Rarity.Common, Inventory.Item.Rarity.Rare, etc.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rarity", meta = (Categories = "Inventory.Item.Rarity"))
	FGameplayTag RarityTag;

	/** If true, randomize rarity during manifest based on weighted random */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rarity")
	bool bRandomizeOnManifest = false;

	/**
	 * Possible rarities for randomization (if bRandomizeOnManifest is true).
	 * Each entry is a rarity tag with associated weight (higher = more likely).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rarity", meta = (Categories = "Inventory.Item.Rarity", EditCondition = "bRandomizeOnManifest"))
	TMap<FGameplayTag, float> RandomWeights;

	/** Sort priority within the container */
	UPROPERTY(EditAnywhere, Category = "Rarity")
	int32 SortPriority = 0;

	/**
	 * Get the display color for this rarity from DeveloperSettings.
	 * @return The configured color, or default if tag not found
	 */
	FLinearColor GetRarityColor() const;

	/**
	 * Get the attribute multiplier for this rarity from DeveloperSettings.
	 * Used in the attribute modification pipeline.
	 * @return The configured multiplier, or default (1.0) if tag not found
	 */
	float GetRarityMultiplier() const;

	/**
	 * Get display text for the rarity (last part of tag name).
	 * e.g., "Inventory.Item.Rarity.Rare" -> "Rare"
	 */
	FText GetRarityDisplayText() const;

	virtual void Manifest(FInv_ItemManifest& OwningManifest) override;
	virtual void CreateFragmentVM(UInv_ItemVM* ItemVM, UObject* Outer) const override;
};

/**
 * Scaling Fragment (Elden Ring Style)
 * Shows attribute scaling grade (E, D, C, B, A, S) that affects item damage/defense.
 * The grade determines how much the item scales with a source attribute (e.g., Strength, Dexterity).
 * Used in the attribute modification pipeline for ItemAttributeFragment category modifiers.
 */
UENUM(BlueprintType)
enum class EInv_ScalingGrade : uint8
{
	None = 0,  // No scaling
	E = 1,     // 0.25x multiplier
	D = 2,     // 0.5x multiplier
	C = 3,     // 0.75x multiplier
	B = 4,     // 1.0x multiplier
	A = 5,     // 1.25x multiplier
	S = 6      // 1.5x multiplier
};

UENUM(BlueprintType)
enum class EInv_ScalingMode : uint8
{
	Multiplicative,  // Value * (1 + GradeMultiplier * SourceAttribute / 100)
	Additive,        // Value + GradeMultiplier * SourceAttribute
	Curve            // Use ScalingCurve for custom falloff
};

USTRUCT(BlueprintType, meta = (DisplayName = "Scaling Fragment"))
struct INVENTORY_API FInv_ScalingFragment : public FInv_InventoryItemFragment
{
	GENERATED_BODY()

public:
	FInv_ScalingFragment()
	{
		// Tag set via default value to avoid static init issues
	}

	/** The scaling grade (E through S) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scaling")
	EInv_ScalingGrade ScalingGrade = EInv_ScalingGrade::C;

	/** How scaling is calculated */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scaling")
	EInv_ScalingMode ScalingMode = EInv_ScalingMode::Multiplicative;

	/** The attribute this scaling draws from (e.g., Strength, Dexterity) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scaling")
	FGameplayAttribute SourceAttribute;

	/** Display label for the attribute (e.g., "STR", "DEX") */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scaling")
	FText AttributeLabel;

	/** Custom scaling curve (used when ScalingMode is Curve) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scaling", meta = (EditCondition = "ScalingMode == EInv_ScalingMode::Curve", EditConditionHides))
	TSoftObjectPtr<UCurveFloat> ScalingCurve;

	/** Only affects modifiers with this category tag (e.g., ItemAttributeFragment) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scaling", meta = (Categories = "FragmentTags"))
	FGameplayTag TargetFragmentTag;

	/** Sort priority within the container */
	UPROPERTY(EditAnywhere, Category = "Scaling")
	int32 SortPriority = 0;

	/**
	 * Calculate the scaled value given a base value and source attribute value.
	 * @param BaseValue The original attribute modifier value
	 * @param SourceAttributeValue The current value of the source attribute (e.g., player's Strength)
	 * @return The final scaled value
	 */
	float CalculateScaledValue(float BaseValue, float SourceAttributeValue) const;

	/**
	 * Get the multiplier for a scaling grade from DeveloperSettings.
	 * Falls back to hardcoded defaults if settings not available.
	 */
	static float GetGradeMultiplier(EInv_ScalingGrade Grade);

	/** Get display text for grade ("E", "D", "C", "B", "A", "S") */
	static FText GetGradeDisplayText(EInv_ScalingGrade Grade);

	/** Get the multiplier for this fragment's scaling grade */
	float GetScalingMultiplier() const { return GetGradeMultiplier(ScalingGrade); }

	virtual void CreateFragmentVM(UInv_ItemVM* ItemVM, UObject* Outer) const override;
};

// ============================================
// Socket System Fragments
// ============================================

/**
 * Socket Slot
 * Represents a single socket that can hold an enhancement or rune item.
 */
USTRUCT(BlueprintType)
struct INVENTORY_API FInv_SocketSlot
{
	GENERATED_BODY()

	/** Type of socket (e.g., Rune, Enhancement, Gem) - determines what can be inserted */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Socket")
	FGameplayTag SocketType;

	/** The item currently slotted (nullptr if empty) - runtime-only, not reflected */
	UInv_InventoryItem* SlottedItem = nullptr;

	/** Check if socket is empty */
	bool IsEmpty() const { return SlottedItem == nullptr; }

	/** Get the slotted item (may be nullptr or stale) */
	UInv_InventoryItem* GetSlottedItem() const { return SlottedItem; }

	/** Set the slotted item */
	void SetSlottedItem(UInv_InventoryItem* Item) { SlottedItem = Item; }
};

/**
 * Socket Fragment
 * Allows an item to have sockets for enhancements and runes.
 * Sockets can be filled with items that have EnhancementFragment or RuneFragment.
 * Socketed items contribute to the attribute modification pipeline.
 */
USTRUCT(BlueprintType, meta = (DisplayName = "Socket Fragment"))
struct INVENTORY_API FInv_SocketFragment : public FInv_InventoryItemFragment
{
	GENERATED_BODY()

public:
	FInv_SocketFragment()
	{
		// Tag set via default value to avoid static init issues
	}

	/** Available socket slots on this item */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sockets")
	TArray<FInv_SocketSlot> Sockets;

	/** Sort priority within the container */
	UPROPERTY(EditAnywhere, Category = "Sockets")
	int32 SortPriority = 0;

	/**
	 * Insert an item into a socket.
	 * @param Item The item to insert (must have EnhancementFragment or RuneFragment)
	 * @param SocketIndex The socket to insert into
	 * @return True if insertion succeeded
	 */
	bool InsertItem(UInv_InventoryItem* Item, int32 SocketIndex);

	/**
	 * Remove an item from a socket.
	 * @param SocketIndex The socket to remove from
	 * @return The removed item, or nullptr if socket was empty
	 */
	UInv_InventoryItem* RemoveItem(int32 SocketIndex);

	/** Get all attribute modifiers from socketed items */
	TArray<const FInv_AttributeModifierFragment*> GetAllSocketedModifiers() const;

	/** Get the number of filled sockets */
	int32 GetFilledSocketCount() const;

	/** Get the total number of sockets */
	int32 GetTotalSocketCount() const { return Sockets.Num(); }

	virtual void CreateFragmentVM(UInv_ItemVM* ItemVM, UObject* Outer) const override;
};

/**
 * Enhancement Fragment
 * Marks an item as an enhancement that can be socketed into equipment.
 * Provides flat bonuses or multipliers to attributes.
 */
USTRUCT(BlueprintType, meta = (DisplayName = "Enhancement Fragment"))
struct INVENTORY_API FInv_EnhancementFragment : public FInv_InventoryItemFragment
{
	GENERATED_BODY()

public:
	FInv_EnhancementFragment()
	{
		// Tag set via default value to avoid static init issues
	}

	/** Type of enhancement (e.g., Enhancement.Damage, Enhancement.Defense) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enhancement")
	FGameplayTag EnhancementType;

	/** Flat bonuses to attributes when socketed */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enhancement")
	TArray<FInv_AttributeModifierFragment> AttributeBonuses;

	/** Multiplier applied to specific attribute types (1.0 = no change) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enhancement")
	float AttributeMultiplier = 1.0f;

	/** Which attribute category tags this enhancement affects */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enhancement", meta = (Categories = "FragmentTags"))
	FGameplayTag TargetFragmentTag;

	/** Sort priority within the container */
	UPROPERTY(EditAnywhere, Category = "Enhancement")
	int32 SortPriority = 0;

	virtual void CreateFragmentVM(UInv_ItemVM* ItemVM, UObject* Outer) const override;
};

/**
 * Rune Fragment
 * Marks an item as a rune that can be socketed into equipment.
 * Runes provide attribute bonuses and may grant special abilities.
 * Applied last in the attribute modification pipeline.
 */
USTRUCT(BlueprintType, meta = (DisplayName = "Rune Fragment"))
struct INVENTORY_API FInv_RuneFragment : public FInv_InventoryItemFragment
{
	GENERATED_BODY()

public:
	FInv_RuneFragment()
	{
		// Tag set via default value to avoid static init issues
	}

	/** Type of rune (e.g., Rune.Fire, Rune.Frost, Rune.Lightning) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rune")
	FGameplayTag RuneType;

	/** Attribute bonuses applied when socketed (added last in pipeline) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rune")
	TArray<FInv_AttributeModifierFragment> AttributeBonuses;

	/** Abilities granted when this rune is socketed */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rune")
	TArray<FInv_AbilityGrantFragment> GrantedAbilities;

	/** Sort priority within the container */
	UPROPERTY(EditAnywhere, Category = "Rune")
	int32 SortPriority = 0;

	virtual void CreateFragmentVM(UInv_ItemVM* ItemVM, UObject* Outer) const override;
};

