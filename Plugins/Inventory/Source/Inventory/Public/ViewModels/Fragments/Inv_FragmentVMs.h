#pragma once

#include "CoreMinimal.h"
#include "ViewModels/Fragments/Inv_FragmentVM.h"
#include "Styling/SlateBrush.h"
#include "GameplayTagContainer.h"
#include "Inv_FragmentVMs.generated.h"


// ============================================
// Enums
// ============================================

/**
 * Style enum for text display.
 */
UENUM(BlueprintType)
enum class EInv_TextStyle : uint8
{
	Default,        // Normal text
	Title,          // Item name, larger/bold
	Subtitle,       // Secondary info
	Description,    // Flavor text, possibly italic
	Lore,           // Lore text, smaller/muted
	Warning,        // Warning text, possibly orange/yellow
	Error           // Error text, possibly red
};

/**
 * Format for displaying numeric values.
 */
UENUM(BlueprintType)
enum class EInv_ValueFormat : uint8
{
	Integer,        // "5"
	Float,          // "5.5"
	Percentage,     // "15%"
	PlusMinus       // "+5" or "-3"
};

/**
 * Color mode for value comparison display.
 */
UENUM(BlueprintType)
enum class EInv_ComparisonResult : uint8
{
	None,           // No comparison (neutral color)
	Better,         // This value is better (green)
	Same,           // Values are equal (neutral)
	Worse           // This value is worse (red)
};


// ============================================
// Image VM
// ============================================

/**
 * ViewModel for displaying an image/icon.
 * Used for item icons, rarity badges, attribute icons, etc.
 */
UCLASS(BlueprintType)
class INVENTORY_API UInv_ImageVM : public UInv_FragmentVM
{
	GENERATED_BODY()

public:
	UInv_ImageVM();

	/** The brush to display */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Image")
	FSlateBrush Brush;

	/** Desired size override (0,0 = use brush size) */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Image")
	FVector2D DesiredSize = FVector2D::ZeroVector;

	/** Optional tint color */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Image")
	FLinearColor TintColor = FLinearColor::White;

	/** Initialize from a texture */
	void InitializeFromTexture(
		UTexture2D* Texture,
		const FGameplayTag& InFragmentTag,
		FVector2D InSize = FVector2D::ZeroVector,
		int32 InSortPriority = 0);

	/** Initialize from an existing brush */
	void InitializeFromBrush(
		const FSlateBrush& InBrush,
		const FGameplayTag& InFragmentTag,
		int32 InSortPriority = 0);

	/** Get the actual size to use (DesiredSize if set, otherwise brush size) */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "Image")
	FVector2D GetDisplaySize() const;
};


// ============================================
// Text VM
// ============================================

/**
 * ViewModel for displaying text.
 * Used for item names, descriptions, flavor text, etc.
 */
UCLASS(BlueprintType)
class INVENTORY_API UInv_TextVM : public UInv_FragmentVM
{
	GENERATED_BODY()

public:
	UInv_TextVM();

	/** The text to display */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Text")
	FText Text;

	/** Text style for visual treatment */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Text")
	EInv_TextStyle Style = EInv_TextStyle::Default;

	/** Optional text color override (White = no override) */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Text")
	FLinearColor TextColor = FLinearColor::White;

	/** Set text and style data */
	void SetTextData(const FText& InText, EInv_TextStyle InStyle, const FGameplayTag& InFragmentTag, int32 InSortPriority = 0);

	/** Set optional text color override */
	void SetTextColor(const FLinearColor& InColor);
};


// ============================================
// Labeled Value VM
// ============================================

/**
 * ViewModel for displaying a label with a value.
 * Used for stats like "Damage: 45", "Armor: +10", "Weight: 2.5 kg"
 */
UCLASS(BlueprintType)
class INVENTORY_API UInv_LabeledValueVM : public UInv_FragmentVM
{
	GENERATED_BODY()

public:
	UInv_LabeledValueVM();

	/** Label text (e.g., "Damage", "Armor", "Weight") */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "LabeledValue")
	FText Label;

	/** The numeric value */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "LabeledValue")
	float Value = 0.f;

	/** Optional suffix (e.g., "kg", "pts", "%") */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "LabeledValue")
	FText Suffix;

	/** How to format the value */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "LabeledValue")
	EInv_ValueFormat Format = EInv_ValueFormat::Integer;

	// ============================================
	// Comparison Support
	// ============================================

	/** Attribute tag for matching during comparison (e.g., Attribute.Health) */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "LabeledValue|Comparison")
	FGameplayTag AttributeTag;

	/** Comparison result for coloring */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "LabeledValue|Comparison")
	EInv_ComparisonResult ComparisonResult = EInv_ComparisonResult::None;

	/** Value from the equipped item for comparison display */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "LabeledValue|Comparison")
	float ComparisonValue = 0.f;

	/** Whether higher values are better (true) or lower (false, e.g., for weight) */
	UPROPERTY(BlueprintReadOnly, Category = "LabeledValue|Comparison")
	bool bHigherIsBetter = true;

	/** Set labeled value data */
	void SetLabeledValueData(
		const FText& InLabel,
		float InValue,
		EInv_ValueFormat InFormat,
		const FGameplayTag& InFragmentTag,
		const FText& InSuffix = FText::GetEmpty(),
		int32 InSortPriority = 0);

	/** Set labeled value with attribute tag for comparison matching */
	void SetLabeledValueDataWithAttribute(
		const FText& InLabel,
		float InValue,
		EInv_ValueFormat InFormat,
		const FGameplayTag& InFragmentTag,
		const FGameplayTag& InAttributeTag,
		bool bInHigherIsBetter = true,
		const FText& InSuffix = FText::GetEmpty(),
		int32 InSortPriority = 0);

	/**
	 * Set comparison against an equipped value.
	 * @param EquippedValue The value from the equipped item
	 */
	void SetComparison(float EquippedValue);

	/** Clear comparison state */
	void ClearComparison();

	/** Get formatted value text based on Format */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "LabeledValue")
	FText GetFormattedValue() const;

	/** Get full display text (value + suffix) */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "LabeledValue")
	FText GetValueWithSuffix() const;

	/** Get color based on comparison result */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "LabeledValue|Comparison")
	FLinearColor GetComparisonColor() const;

	/** Get formatted comparison delta text (e.g., "+5" or "-3") */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "LabeledValue|Comparison")
	FText GetComparisonDeltaText() const;

	/** Whether comparison is active */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "LabeledValue|Comparison")
	bool HasComparison() const { return ComparisonResult != EInv_ComparisonResult::None; }
};


// ============================================
// Timer VM
// ============================================

/**
 * ViewModel for displaying timer/progress information.
 * Used for perishable items, crafting timers, cooldowns, etc.
 */
UCLASS(BlueprintType)
class INVENTORY_API UInv_TimerVM : public UInv_FragmentVM
{
	GENERATED_BODY()

public:
	UInv_TimerVM();

	/** Progress as 0.0-1.0 (0 = just started, 1 = complete) */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Timer")
	float Progress = 0.f;

	/** Remaining time in seconds */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Timer")
	float RemainingTime = 0.f;

	/** Total time (target time) in seconds */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Timer")
	float TotalTime = 0.f;

	/** Whether the timer is paused */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Timer")
	bool bIsPaused = false;

	/** Whether the timer has completed */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Timer")
	bool bIsComplete = false;

	/** Optional label for the timer (e.g., "Freshness", "Cooldown") */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Timer")
	FText Label;

	/**
	 * Refresh ViewModel data from fragment values.
	 * Called during initial setup and by OnFragmentUpdated.
	 */
	void RefreshFromTimerFragment(
		float InProgress,
		float InRemainingTime,
		float InTotalTime,
		bool bInPaused,
		bool bInComplete,
		const FText& InLabel = FText::GetEmpty());

	/**
	 * Called when the bound fragment broadcasts an update.
	 * This is the delegate callback bound in CreateFragmentVM.
	 */
	void OnFragmentUpdated(UObject* Fragment);

	/**
	 * UFUNCTION callback for dynamic delegate binding.
	 * Called when the timer fragment's OnTick fires.
	 */
	UFUNCTION()
	void HandleFragmentTick();

	/** Weak reference to the source fragment for updates */
	TWeakObjectPtr<UObject> SourceFragment;

	/** Get formatted remaining time (e.g., "1:30", "0:45") */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "Timer")
	FText GetFormattedRemainingTime() const;

	/** Get progress as percentage text (e.g., "75%") */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "Timer")
	FText GetProgressPercent() const;

	/** Get inverted progress (for freshness: 100% = fresh, 0% = spoiled) */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "Timer")
	float GetInvertedProgress() const;
};


// ============================================
// Comparison Color
// ============================================

// ============================================
// Modifier Container VM
// ============================================

/**
 * Container ViewModel for attribute modifiers.
 * Used by ConsumableFragment and EquipmentFragment to display their nested modifiers.
 * Holds an array of child LabeledValueVMs for each attribute modifier.
 */
UCLASS(BlueprintType)
class INVENTORY_API UInv_ModifierContainerVM : public UInv_FragmentVM
{
	GENERATED_BODY()

public:
	UInv_ModifierContainerVM();

	/** Title for the container (e.g., "Effects", "Stats") */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Modifier")
	FText ContainerTitle;

	/** Child VMs for each modifier */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Modifier")
	TArray<TObjectPtr<UInv_LabeledValueVM>> ModifierVMs;

	/** Whether this is for consumable (temporary) or equipment (permanent while equipped) */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Modifier")
	bool bIsConsumable = false;

	/**
	 * Setup the container with a title.
	 * @param InTitle Title for the container
	 * @param InFragmentTag The fragment tag for container matching
	 * @param bInConsumable True if these are consumable effects
	 * @param InSortPriority Sort priority within container
	 */
	void SetupContainer(
		const FText& InTitle,
		const FGameplayTag& InFragmentTag,
		bool bInConsumable,
		int32 InSortPriority = 0);

	/**
	 * Add a child modifier VM.
	 * @param ModifierVM The modifier VM to add
	 */
	void AddModifier(UInv_LabeledValueVM* ModifierVM);

	/**
	 * Set comparison values from an equipped item.
	 * Updates all child VMs with comparison colors.
	 * @param EquippedModifiers Modifiers from the currently equipped item
	 */
	void SetComparisonValues(const TArray<UInv_LabeledValueVM*>& EquippedModifiers);

	/**
	 * Clear comparison highlighting from all child VMs.
	 */
	void ClearComparison();

	/** Get number of modifiers */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "Modifier")
	int32 GetModifierCount() const { return ModifierVMs.Num(); }

	/** Get visibility based on whether we have modifiers */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "Modifier")
	ESlateVisibility GetContainerVisibility() const;
};


// ============================================
// Ability Grant VM
// ============================================

/**
 * ViewModel for displaying a granted ability.
 * Exposes all data from AbilityDefinition for nested composite display.
 */
UCLASS(BlueprintType)
class INVENTORY_API UInv_AbilityGrantVM : public UInv_FragmentVM
{
	GENERATED_BODY()

public:
	UInv_AbilityGrantVM();

	/** Ability name for display */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Ability")
	FText AbilityName;

	/** Ability description */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Ability")
	FText AbilityDescription;

	/** Ability level (float for flexibility) */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Ability")
	float AbilityLevel = 1.f;

	/** Whether this is a permanent unlock */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Ability")
	bool bIsPermanent = false;

	/** Icon for the ability */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Ability")
	FSlateBrush AbilityIcon;

	/**
	 * Set ability data from AbilityDefinition.
	 */
	void SetAbilityData(
		const FText& InName,
		const FText& InDescription,
		UTexture2D* InIcon,
		float InLevel,
		bool bInPermanent,
		const FGameplayTag& InFragmentTag,
		int32 InSortPriority = 0);

	/** Get formatted level text */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "Ability")
	FText GetLevelText() const;
};


// ============================================
// Set Membership VM
// ============================================

class UInv_SetDefinition;

/**
 * Display data for a single set bonus threshold tier.
 */
USTRUCT(BlueprintType)
struct INVENTORY_API FInv_SetThresholdDisplayData
{
	GENERATED_BODY()

	/** Number of pieces required for this tier */
	UPROPERTY(BlueprintReadOnly, Category = "Set")
	int32 RequiredPieces = 0;

	/** Description of the bonus */
	UPROPERTY(BlueprintReadOnly, Category = "Set")
	FText BonusDescription;

	/** Whether this tier is currently active (enough pieces equipped) */
	UPROPERTY(BlueprintReadOnly, Category = "Set")
	bool bIsActive = false;
};

/**
 * ViewModel for displaying set membership information.
 * Used to show which set an item belongs to and current set bonus progress.
 */
UCLASS(BlueprintType)
class INVENTORY_API UInv_SetMembershipVM : public UInv_FragmentVM
{
	GENERATED_BODY()

public:
	UInv_SetMembershipVM();

	/** Name of the equipment set */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Set")
	FText SetName;

	/** Set identification tag */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Set")
	FGameplayTag SetTag;

	/** Name of this piece within the set (e.g., "Dragon Helmet") */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Set")
	FText PieceName;

	/** Number of set pieces currently equipped */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Set")
	int32 EquippedCount = 0;

	/** Total number of pieces in the set */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Set")
	int32 TotalPieces = 0;

	/** All threshold tiers with their active state */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Set")
	TArray<FInv_SetThresholdDisplayData> ThresholdTiers;

	/** Reference to the set definition for querying */
	UPROPERTY(BlueprintReadOnly, Category = "Set")
	TWeakObjectPtr<UInv_SetDefinition> SetDefinitionRef;

	/**
	 * Initialize the ViewModel from a set definition.
	 * @param SetDef The set definition
	 * @param InPieceName Display name for this specific piece
	 * @param InFragmentTag The fragment tag for sorting/matching
	 * @param InSortPriority Sort priority within container
	 */
	void InitFromSetDefinition(
		UInv_SetDefinition* SetDef,
		const FText& InPieceName,
		const FGameplayTag& InFragmentTag,
		int32 InSortPriority = 0);

	/**
	 * Update the equipped count and refresh tier active states.
	 * Called when equipment changes affect set piece counts.
	 * @param NewEquippedCount The new number of equipped pieces
	 */
	UFUNCTION(BlueprintCallable, Category = "Set")
	void UpdateEquippedCount(int32 NewEquippedCount);

	/** Get formatted progress text (e.g., "2/5") */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "Set")
	FText GetProgressText() const;

	/** Get progress as a ratio (0.0 - 1.0) */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "Set")
	float GetProgressRatio() const;

	/** Check if any set bonus is currently active */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "Set")
	bool HasActiveBonus() const;

	/** Get the highest active threshold tier */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "Set")
	int32 GetHighestActiveThreshold() const;
};
