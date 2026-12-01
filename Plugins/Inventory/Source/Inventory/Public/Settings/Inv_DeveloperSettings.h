#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "GameplayTagContainer.h"
#include "StructUtils/InstancedStruct.h"
#include "Inv_DeveloperSettings.generated.h"

class UInv_PrimaryGameLayout;
class UCommonActivatableWidget;
class UInv_ItemFragmentPreset;
class UInv_HoverItem;
class UDataTable;
class UTexture2D;
class AInv_WeaponActorStatic;
class AInv_WeaponActorSkeletal;
class AInv_ItemWorldActorStatic;
class AInv_ItemWorldActorSkeletal;
struct FInv_ItemFragment;
struct FInv_ItemManifest;
struct FInv_ItemData;

/**
 * Developer settings for the Inventory plugin.
 * Configure these in Project Settings > Game > Inventory Settings.
 */
UCLASS(config=Game, defaultconfig, meta=(DisplayName="Inventory Settings"))
class INVENTORY_API UInv_DeveloperSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UInv_DeveloperSettings();

	/** Get the singleton settings instance */
	static const UInv_DeveloperSettings* Get();

	// ============================================
	// UI Settings
	// ============================================

	/** The primary game layout widget class (contains the UI layer stacks) */
	UPROPERTY(Config, EditAnywhere, Category = "UI|Layout", meta = (AllowAbstract = "false"))
	TSoftClassPtr<UInv_PrimaryGameLayout> PrimaryGameLayoutClass;

	/** The HUD widget class to push to the game layer */
	UPROPERTY(Config, EditAnywhere, Category = "UI|HUD", meta = (AllowAbstract = "false"))
	TSoftClassPtr<UCommonActivatableWidget> HUDWidgetClass;

	// ============================================
	// HoverItem Settings
	// ============================================

	/** Widget class to use for the HoverItem (cursor-following picked up item) */
	UPROPERTY(Config, EditAnywhere, Category = "UI|HoverItem", meta = (AllowAbstract = "false"))
	TSubclassOf<UInv_HoverItem> HoverItemWidgetClass;

	/** Size of the HoverItem widget in pixels */
	UPROPERTY(Config, EditAnywhere, Category = "UI|HoverItem", meta = (ClampMin = "16.0", ClampMax = "256.0"))
	float HoverItemSize = 64.f;

	// ============================================
	// Item Description Settings
	// ============================================

	/** Delay before showing item description tooltip (seconds) */
	UPROPERTY(Config, EditAnywhere, Category = "UI|Tooltips", meta = (ClampMin = "0.0", ClampMax = "5.0"))
	float DescriptionTooltipDelay = 0.5f;

	/** Delay before showing equipped item comparison tooltip (seconds) */
	UPROPERTY(Config, EditAnywhere, Category = "UI|Tooltips", meta = (ClampMin = "0.0", ClampMax = "5.0"))
	float EquippedComparisonTooltipDelay = 0.5f;

	// ============================================
	// Drop Settings
	// ============================================

	/** Minimum angle offset when dropping items (degrees) */
	UPROPERTY(Config, EditAnywhere, Category = "Inventory|Drop", meta = (ClampMin = "-180.0", ClampMax = "180.0"))
	float DropSpawnAngleMin = -85.f;

	/** Maximum angle offset when dropping items (degrees) */
	UPROPERTY(Config, EditAnywhere, Category = "Inventory|Drop", meta = (ClampMin = "-180.0", ClampMax = "180.0"))
	float DropSpawnAngleMax = 85.f;

	/** Minimum distance from player when dropping items */
	UPROPERTY(Config, EditAnywhere, Category = "Inventory|Drop", meta = (ClampMin = "0.0"))
	float DropSpawnDistanceMin = 10.f;

	/** Maximum distance from player when dropping items */
	UPROPERTY(Config, EditAnywhere, Category = "Inventory|Drop", meta = (ClampMin = "0.0"))
	float DropSpawnDistanceMax = 50.f;

	/** Relative spawn elevation below player */
	UPROPERTY(Config, EditAnywhere, Category = "Inventory|Drop")
	float RelativeSpawnElevation = 70.f;

	// ============================================
	// Item Data Settings
	// ============================================

	/**
	 * Fragments added to ALL items globally.
	 * Applied first, before tag presets (priority 0).
	 * Useful for universal fragments like default grid size, rarity display, etc.
	 */
	UPROPERTY(Config, EditAnywhere, Category = "Inventory|Item Data", meta = (ExcludeBaseStruct))
	TArray<TInstancedStruct<FInv_ItemFragment>> DefaultItemFragments;

	/**
	 * Map of GameplayTag to Fragment Preset.
	 * When an item's ItemType tag matches a key, that preset's fragments are merged.
	 * Multiple presets can be assigned to different tags for flexible composition.
	 */
	UPROPERTY(Config, EditAnywhere, Category = "Inventory|Item Data", meta = (Categories = "Inventory.Item"))
	TMap<FGameplayTag, TSoftObjectPtr<UInv_ItemFragmentPreset>> TagPresets;

	/**
	 * The main item DataTable containing all game items.
	 * Each row should be an FInv_ItemData struct.
	 */
	UPROPERTY(Config, EditAnywhere, Category = "Inventory|Item Data")
	TSoftObjectPtr<UDataTable> ItemDataTable;

	// ============================================
	// Equipment UI Settings
	// ============================================

	/**
	 * Map of equipment type tag to empty slot icon.
	 * Used by EquipSlotVM to display appropriate icons for empty equipment slots.
	 */
	UPROPERTY(Config, EditAnywhere, Category = "UI|Equipment", meta = (Categories = "Inventory.Equipment"))
	TMap<FGameplayTag, TSoftObjectPtr<UTexture2D>> EquipmentSlotIcons;

	/** Fallback icon used when no specific icon is configured for an equipment type */
	UPROPERTY(Config, EditAnywhere, Category = "UI|Equipment")
	TSoftObjectPtr<UTexture2D> DefaultEmptySlotIcon;

	/** Tint color applied to empty slot icons */
	UPROPERTY(Config, EditAnywhere, Category = "UI|Equipment")
	FLinearColor EmptySlotIconTint = FLinearColor(0.5f, 0.5f, 0.5f, 0.6f);

	/**
	 * Get the empty slot icon for a given equipment type.
	 * Falls back to DefaultEmptySlotIcon if no specific icon is configured.
	 * @param EquipmentTypeTag The equipment type tag to get icon for
	 * @return The loaded icon texture, or nullptr if not found
	 */
	UTexture2D* GetEmptySlotIcon(const FGameplayTag& EquipmentTypeTag) const;

	// ============================================
	// Weapon Actor Settings
	// ============================================

	/** Class to spawn for static mesh weapons (allows Blueprint subclass) */
	UPROPERTY(Config, EditAnywhere, Category = "Equipment|Weapons", meta = (AllowAbstract = "false"))
	TSubclassOf<AInv_WeaponActorStatic> StaticWeaponActorClass;

	/** Class to spawn for skeletal mesh weapons (allows Blueprint subclass) */
	UPROPERTY(Config, EditAnywhere, Category = "Equipment|Weapons", meta = (AllowAbstract = "false"))
	TSubclassOf<AInv_WeaponActorSkeletal> SkeletalWeaponActorClass;

	/** Time in seconds before idle weapon actors are destroyed (default 300s = 5 min) */
	UPROPERTY(Config, EditAnywhere, Category = "Equipment|Weapons", meta = (ClampMin = "0.0"))
	float WeaponActorIdleDestroyDelay = 300.f;

	// ============================================
	// Armor Settings
	// ============================================

	/** If true, armor uses mesh merge on character by default. If false, spawns actor attachment. */
	UPROPERTY(Config, EditAnywhere, Category = "Equipment|Armor")
	bool bDefaultArmorMeshMerge = true;

	// ============================================
	// Pickup Actor Settings
	// ============================================

	/** Class to spawn for static mesh item pickups (allows Blueprint subclass) */
	UPROPERTY(Config, EditAnywhere, Category = "Inventory|Pickups", meta = (AllowAbstract = "false"))
	TSubclassOf<AInv_ItemWorldActorStatic> StaticPickupActorClass;

	/** Class to spawn for skeletal mesh item pickups (allows Blueprint subclass) */
	UPROPERTY(Config, EditAnywhere, Category = "Inventory|Pickups", meta = (AllowAbstract = "false"))
	TSubclassOf<AInv_ItemWorldActorSkeletal> SkeletalPickupActorClass;

	// ============================================
	// Item Progression - Rarity
	// ============================================

	/**
	 * Map of rarity tag to display color.
	 * RarityFragment uses this to get colors based on GameplayTag.
	 * Tags: Inventory.Item.Rarity.Common, .Uncommon, .Rare, .Epic, .Legendary, .Mythic
	 */
	UPROPERTY(Config, EditAnywhere, Category = "Item Progression|Rarity", meta = (Categories = "Inventory.Item.Rarity"))
	TMap<FGameplayTag, FLinearColor> RarityColors;

	/**
	 * Map of rarity tag to attribute multiplier.
	 * Used in the attribute modification pipeline.
	 * Example: Common=1.0, Uncommon=1.1, Rare=1.2, Epic=1.3, Legendary=1.5, Mythic=2.0
	 */
	UPROPERTY(Config, EditAnywhere, Category = "Item Progression|Rarity", meta = (Categories = "Inventory.Item.Rarity"))
	TMap<FGameplayTag, float> RarityMultipliers;

	/** Default color for unknown/unset rarity */
	UPROPERTY(Config, EditAnywhere, Category = "Item Progression|Rarity")
	FLinearColor DefaultRarityColor = FLinearColor::White;

	/** Default multiplier for unknown/unset rarity */
	UPROPERTY(Config, EditAnywhere, Category = "Item Progression|Rarity", meta = (ClampMin = "0.1", ClampMax = "3.0"))
	float DefaultRarityMultiplier = 1.0f;

	/**
	 * Get the color for a rarity tag.
	 * Falls back to DefaultRarityColor if tag not found.
	 */
	FLinearColor GetRarityColor(const FGameplayTag& RarityTag) const;

	/**
	 * Get the attribute multiplier for a rarity tag.
	 * Falls back to DefaultRarityMultiplier if tag not found.
	 */
	float GetRarityMultiplier(const FGameplayTag& RarityTag) const;

	// ============================================
	// Item Progression - Quality
	// ============================================

	/**
	 * Multipliers for each quality grade.
	 * Index corresponds to EInv_ItemQuality enum value.
	 * Order: Poor, Normal, Fine, Superior, Exceptional, Masterwork, Perfect
	 */
	UPROPERTY(Config, EditAnywhere, Category = "Item Progression|Quality", meta = (EditFixedSize))
	TArray<float> QualityMultipliers;

	/** Default multiplier when quality is not set */
	UPROPERTY(Config, EditAnywhere, Category = "Item Progression|Quality", meta = (ClampMin = "0.1", ClampMax = "3.0"))
	float DefaultQualityMultiplier = 1.0f;

	/**
	 * Get the attribute multiplier for a quality grade.
	 * @param Quality The quality enum value
	 * @return The multiplier for this quality
	 */
	float GetQualityMultiplier(uint8 Quality) const;

	// ============================================
	// Item Progression - Scaling
	// ============================================

	/**
	 * Multipliers for each scaling grade (Elden Ring style).
	 * Index corresponds to EInv_ScalingGrade enum value.
	 * Order: None, E, D, C, B, A, S
	 * Default: 0.0, 0.25, 0.5, 0.75, 1.0, 1.25, 1.5
	 */
	UPROPERTY(Config, EditAnywhere, Category = "Item Progression|Scaling", meta = (EditFixedSize))
	TArray<float> ScalingGradeMultipliers;

	/**
	 * Get the multiplier for a scaling grade.
	 * @param Grade The scaling grade enum value
	 * @return The multiplier for this grade
	 */
	float GetScalingGradeMultiplier(uint8 Grade) const;

	// ============================================
	// Fragment Merge Utilities
	// ============================================

	/**
	 * Merge fragments from source into target manifest.
	 * @param Target The manifest to merge fragments into
	 * @param SourceFragments Fragments to add
	 * @param bOverwrite If true, replace existing fragments of same FragmentTag
	 */
	static void MergeFragments(
		FInv_ItemManifest& Target,
		const TArray<TInstancedStruct<FInv_ItemFragment>>& SourceFragments,
		bool bOverwrite = false
	);

	/**
	 * Build a complete manifest from item data with all merged fragments.
	 * Merge order: GlobalDefaults -> TagPresets (by priority) -> ItemDefined
	 * @param ItemData The source item data
	 * @return Complete manifest with all fragments merged
	 */
	static FInv_ItemManifest BuildMergedManifest(const FInv_ItemData& ItemData);

	/**
	 * Get matching presets for an item type tag (in priority order).
	 * @param ItemType The item's type tag
	 * @return Array of loaded presets that match, sorted by priority
	 */
	TArray<UInv_ItemFragmentPreset*> GetMatchingPresets(const FGameplayTag& ItemType) const;

	// ============================================
	// UDeveloperSettings Interface
	// ============================================

	virtual FName GetCategoryName() const override { return FName("Game"); }
	virtual FName GetSectionName() const override { return FName("Inventory Settings"); }

#if WITH_EDITOR
	virtual FText GetSectionText() const override { return NSLOCTEXT("InventorySettings", "SectionText", "Inventory Settings"); }
	virtual FText GetSectionDescription() const override { return NSLOCTEXT("InventorySettings", "SectionDesc", "Configure the Inventory plugin settings."); }
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;

	/** Force all ItemDataTable rows to rebuild their preset fragments */
	void RefreshAllItemDataRows() const;
#endif
};
