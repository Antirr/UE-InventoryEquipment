#pragma once

#include "CoreMinimal.h"
#include "HotbarManagement/Components/Inv_HotbarComponent.h"
#include "InputCoreTypes.h"
#include "Inv_ResponsiveHotbarComponent.generated.h"

class UInputMappingContext;
class UInputAction;
class UEnhancedInputComponent;

/**
 * Player-specific hotbar component with rebindable input handling.
 *
 * Supports variable number of slot keys and configurable cycle keys.
 * All keys can be rebound at runtime via the Settings menu.
 *
 * Uses Enhanced Input System with dynamically generated InputActions and IMC.
 */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent), Blueprintable)
class INVENTORY_API UInv_ResponsiveHotbarComponent : public UInv_HotbarComponent
{
	GENERATED_BODY()

public:
	UInv_ResponsiveHotbarComponent();

	// ============================================
	// Key Bindings (rebindable at runtime)
	// ============================================

	/**
	 * Keys for direct slot selection.
	 * Array length determines number of directly selectable slots.
	 * Index 0 = first slot key, Index N = Nth slot key.
	 * Leave empty for cycle-only hotbars (e.g., Elden Ring weapons).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Input|Bindings")
	TArray<FKey> SlotKeys;

	/** Key for cycling to next slot (e.g., MouseWheelUp, DPad_Right) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Input|Bindings")
	FKey CycleNextKey;

	/** Key for cycling to previous slot (e.g., MouseWheelDown, DPad_Left) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Input|Bindings")
	FKey CyclePreviousKey;

	/** Key for using the selected item */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Input|Bindings")
	FKey UseItemKey;

	// ============================================
	// Input Configuration
	// ============================================

	/** Priority for the Input Mapping Context (higher = takes precedence) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input|Config")
	int32 IMCPriority = 2;

	/** Display name for this hotbar in settings UI */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input|Config")
	FText HotbarDisplayName;

	// ============================================
	// Runtime Rebinding
	// ============================================

	/**
	 * Rebind a slot key at runtime.
	 * @param SlotIndex Which slot to rebind (0-based)
	 * @param NewKey The new key to bind
	 */
	UFUNCTION(BlueprintCallable, Category = "Input|Rebinding")
	void SetSlotKey(int32 SlotIndex, FKey NewKey);

	/**
	 * Add a new slot key binding.
	 * Appends to the end of the SlotKeys array.
	 * @param NewKey The key to bind to the new slot
	 */
	UFUNCTION(BlueprintCallable, Category = "Input|Rebinding")
	void AddSlotKey(FKey NewKey);

	/**
	 * Remove a slot key binding.
	 * @param SlotIndex Which slot key to remove
	 */
	UFUNCTION(BlueprintCallable, Category = "Input|Rebinding")
	void RemoveSlotKey(int32 SlotIndex);

	/** Set the cycle next key */
	UFUNCTION(BlueprintCallable, Category = "Input|Rebinding")
	void SetCycleNextKey(FKey NewKey);

	/** Set the cycle previous key */
	UFUNCTION(BlueprintCallable, Category = "Input|Rebinding")
	void SetCyclePreviousKey(FKey NewKey);

	/** Set the use item key */
	UFUNCTION(BlueprintCallable, Category = "Input|Rebinding")
	void SetUseItemKey(FKey NewKey);

	/**
	 * Apply current key bindings.
	 * Rebuilds the InputActions and IMC, then re-registers with Enhanced Input.
	 * Call this after changing any bindings.
	 */
	UFUNCTION(BlueprintCallable, Category = "Input|Rebinding")
	void ApplyKeyBindings();

	// ============================================
	// Query
	// ============================================

	/** Get number of directly selectable slots (SlotKeys array length) */
	UFUNCTION(BlueprintPure, Category = "Input|Query")
	int32 GetNumSlotKeys() const { return SlotKeys.Num(); }

	/** Get the key bound to a slot */
	UFUNCTION(BlueprintPure, Category = "Input|Query")
	FKey GetSlotKey(int32 SlotIndex) const;

	// ============================================
	// Events
	// ============================================

	/** Called when key bindings are changed and applied */
	DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnKeyBindingsChanged);
	UPROPERTY(BlueprintAssignable, Category = "Input|Events")
	FOnKeyBindingsChanged OnKeyBindingsChanged;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	// ============================================
	// Generated Enhanced Input Assets (runtime)
	// ============================================

	/** Dynamically created InputActions for slot selection */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UInputAction>> GeneratedSlotActions;

	/** Dynamically created InputAction for cycle next */
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> GeneratedCycleNextAction;

	/** Dynamically created InputAction for cycle previous */
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> GeneratedCyclePrevAction;

	/** Dynamically created InputAction for use item */
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> GeneratedUseItemAction;

	/** Dynamically created IMC with key mappings */
	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> GeneratedIMC;

	/** Cached EnhancedInputComponent for unbinding */
	TWeakObjectPtr<UEnhancedInputComponent> BoundInputComponent;

	/** Binding handles for cleanup */
	TArray<uint32> SlotBindingHandles;
	uint32 CycleNextBindingHandle = 0;
	uint32 CyclePrevBindingHandle = 0;
	uint32 UseItemBindingHandle = 0;

	// ============================================
	// Internal
	// ============================================

	/** Build InputActions and IMC from current FKey bindings */
	void BuildEnhancedInputAssets();

	/** Bind all input actions to handlers */
	void BindInputActions();

	/** Unbind all input actions */
	void UnbindInputActions();

	/** Register IMC with Enhanced Input Subsystem */
	void RegisterInputMappingContext();

	/** Unregister IMC from Enhanced Input Subsystem */
	void UnregisterInputMappingContext();

	/** Get the Enhanced Input Subsystem for the local player */
	class UEnhancedInputLocalPlayerSubsystem* GetEnhancedInputSubsystem() const;

	/** Get the EnhancedInputComponent from the owning PlayerController */
	UEnhancedInputComponent* GetEnhancedInputComponent() const;

	// ============================================
	// Input Handlers
	// ============================================

	/** Handle slot selection - uses captured slot index */
	void HandleSlotSelected(int32 SlotIndex);

	/** Handle cycle next input */
	void HandleCycleNext();

	/** Handle cycle previous input */
	void HandleCyclePrevious();

	/** Handle use item input */
	void HandleUseItem();
};
