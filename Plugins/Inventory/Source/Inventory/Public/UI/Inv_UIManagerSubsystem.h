#pragma once

#include "CoreMinimal.h"
#include "Subsystems/LocalPlayerSubsystem.h"
#include "GameplayTagContainer.h"
#include "Components/SlateWrapperTypes.h"
#include "Inv_UIManagerSubsystem.generated.h"

class UInv_PrimaryGameLayout;
class UCommonActivatableWidget;
class UInv_HUDWidget;
class UInv_SelectionVM;

/**
 * Local player subsystem that manages the UI state and layer operations.
 * Provides centralized access to the primary game layout and common UI operations.
 */
UCLASS()
class INVENTORY_API UInv_UIManagerSubsystem : public ULocalPlayerSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Get the primary game layout for this player */
	UFUNCTION(BlueprintCallable, Category = "UI")
	UInv_PrimaryGameLayout* GetPrimaryGameLayout() const;

	/** Create and add the primary game layout to the viewport */
	UFUNCTION(BlueprintCallable, Category = "UI")
	void CreatePrimaryGameLayout();

	/**
	 * Push a widget to a specific UI layer.
	 * @param LayerTag The UI layer to push to
	 * @param WidgetClass The widget class to create
	 * @param bPersistent If true, reuses existing widget of same class (shows/activates); if false, always creates new
	 * @return The widget instance
	 */
	UFUNCTION(BlueprintCallable, Category = "UI|Layers")
	UCommonActivatableWidget* PushWidgetToLayer(FGameplayTag LayerTag, TSubclassOf<UCommonActivatableWidget> WidgetClass, bool bPersistent = false);

	/**
	 * Pop a widget from a UI layer.
	 * @param Widget The widget to pop
	 * @param bDestroy If true, removes and destroys; if false, just hides (for persistent widgets)
	 */
	UFUNCTION(BlueprintCallable, Category = "UI|Layers")
	void PopWidgetFromLayer(UCommonActivatableWidget* Widget, bool bDestroy = true);

	// ============================================
	// Persistent Widget Management
	// ============================================

	/**
	 * Get a persistent widget by class (if it exists).
	 * @param WidgetClass The widget class to find
	 * @return The widget instance, or nullptr if not created yet
	 */
	UFUNCTION(BlueprintPure, Category = "UI|Persistent")
	UCommonActivatableWidget* GetPersistentWidget(TSubclassOf<UCommonActivatableWidget> WidgetClass) const;

	/**
	 * Show a persistent widget (activates and adds to layer stack).
	 * Creates the widget on the specified layer if it doesn't exist yet.
	 * If widget was previously deactivated, re-adds it to the stack via AddWidgetInstance.
	 * @param WidgetClass The widget class to show
	 * @param LayerTag The layer to create on (used for initial creation and re-adding)
	 * @return The widget instance
	 */
	UFUNCTION(BlueprintCallable, Category = "UI|Persistent")
	UCommonActivatableWidget* ShowPersistentWidget(
		TSubclassOf<UCommonActivatableWidget> WidgetClass,
		FGameplayTag LayerTag
	);

	/**
	 * Hide a persistent widget (deactivates and removes from stack, but preserves instance).
	 * The widget can be re-shown later via ShowPersistentWidget.
	 * @param WidgetClass The widget class to hide
	 */
	UFUNCTION(BlueprintCallable, Category = "UI|Persistent")
	void HidePersistentWidget(TSubclassOf<UCommonActivatableWidget> WidgetClass);

	/**
	 * Check if a persistent widget is currently active (in the layer stack).
	 * @param WidgetClass The widget class to check
	 * @return True if widget exists and is currently activated
	 */
	UFUNCTION(BlueprintPure, Category = "UI|Persistent")
	bool IsPersistentWidgetActive(TSubclassOf<UCommonActivatableWidget> WidgetClass) const;

	/** Show a modal widget (item popup, confirm dialog, etc.) */
	UFUNCTION(BlueprintCallable, Category = "UI|Modal")
	UCommonActivatableWidget* ShowModal(TSubclassOf<UCommonActivatableWidget> ModalClass);

	/** Hide the active modal widget */
	UFUNCTION(BlueprintCallable, Category = "UI|Modal")
	void HideActiveModal();

	// ============================================
	// Overlay Layer (for tooltips, item descriptions)
	// ============================================

	/** Push a widget to the overlay layer */
	UFUNCTION(BlueprintCallable, Category = "UI|Overlay")
	UCommonActivatableWidget* PushOverlayWidget(TSubclassOf<UCommonActivatableWidget> WidgetClass);

	/** Pop the overlay widget */
	UFUNCTION(BlueprintCallable, Category = "UI|Overlay")
	void PopOverlayWidget();

	/** Get the active overlay widget (if any) */
	UFUNCTION(BlueprintCallable, Category = "UI|Overlay")
	UCommonActivatableWidget* GetActiveOverlayWidget() const { return ActiveOverlayWidget.Get(); }

	// ============================================
	// HUD Layer (persistent game UI)
	// ============================================

	/** Create and show the HUD widget (pushes to Game layer as persistent) */
	UFUNCTION(BlueprintCallable, Category = "UI|HUD")
	void ShowHUD();

	/** Get the active HUD widget (if any) */
	UFUNCTION(BlueprintCallable, Category = "UI|HUD")
	UCommonActivatableWidget* GetActiveHUDWidget() const { return ActiveHUDWidget.Get(); }

	/** Get the HUD widget as the typed class (returns null if not a UInv_HUDWidget) */
	UFUNCTION(BlueprintCallable, Category = "UI|HUD")
	UInv_HUDWidget* GetHUDWidget() const;

	// ============================================
	// Selection ViewModel (shared by all inventory widgets)
	// ============================================

	/**
	 * Get the SelectionVM for this local player.
	 * All inventory widgets should use this to track/query selection state.
	 * Creates the SelectionVM on first access if needed.
	 */
	UFUNCTION(BlueprintCallable, Category = "UI|Selection")
	UInv_SelectionVM* GetSelectionVM();

protected:
	/** The primary game layout class to instantiate */
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UInv_PrimaryGameLayout> PrimaryGameLayoutClass;

	/** The HUD widget class to use */
	UPROPERTY(EditDefaultsOnly, Category = "UI|HUD")
	TSubclassOf<UCommonActivatableWidget> HUDWidgetClass;

private:
	/** Cached reference to the primary game layout */
	UPROPERTY(Transient)
	TObjectPtr<UInv_PrimaryGameLayout> PrimaryGameLayout;

	/** Cached reference to the active overlay widget */
	UPROPERTY(Transient)
	TWeakObjectPtr<UCommonActivatableWidget> ActiveOverlayWidget;

	/** Cached reference to the active HUD widget */
	UPROPERTY(Transient)
	TWeakObjectPtr<UCommonActivatableWidget> ActiveHUDWidget;

	/** Cached reference to the active modal widget */
	UPROPERTY(Transient)
	TWeakObjectPtr<UCommonActivatableWidget> ActiveModalWidget;

	/** Selection ViewModel for this local player - shared by all inventory widgets */
	UPROPERTY(Transient)
	TObjectPtr<UInv_SelectionVM> SelectionVM;

	/** Info about a persistent widget including its layer */
	struct FPersistentWidgetInfo
	{
		TObjectPtr<UCommonActivatableWidget> Widget;
		FGameplayTag LayerTag;
	};

	/** Map of persistent widgets by class (created once, re-pushed to stack when shown) */
	TMap<TSubclassOf<UCommonActivatableWidget>, FPersistentWidgetInfo> PersistentWidgets;

	/** Get the owning player controller */
	APlayerController* GetPlayerController() const;

	/** Load widget classes from DeveloperSettings */
	void LoadClassesFromSettings();
};
