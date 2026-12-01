#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "GameplayTagContainer.h"
#include "Inv_PrimaryGameLayout.generated.h"

class UCommonActivatableWidget;
class UCommonActivatableWidgetStack;

/**
 * Primary game layout widget that manages UI layers (Game, Menu, Modal).
 * This widget should be created once and persist throughout the game session.
 * Each layer contains a UCommonActivatableWidgetStack for managing widgets.
 */
UCLASS(Abstract, BlueprintType)
class INVENTORY_API UInv_PrimaryGameLayout : public UCommonUserWidget
{
	GENERATED_BODY()

public:
	/** Get the primary game layout for a given player controller */
	static UInv_PrimaryGameLayout* GetPrimaryGameLayoutForPlayer(const APlayerController* PC);

	/** Push a widget to a specific UI layer (creates new instance) */
	UFUNCTION(BlueprintCallable, Category = "UI|Layers")
	UCommonActivatableWidget* PushWidgetToLayer(FGameplayTag LayerTag, TSubclassOf<UCommonActivatableWidget> WidgetClass);

	/**
	 * Add an existing widget instance to a layer stack.
	 * Use this to re-add a widget that was previously deactivated.
	 * @param LayerTag The layer to add the widget to
	 * @param Widget The existing widget instance to add
	 * @return True if successfully added, false otherwise
	 */
	UFUNCTION(BlueprintCallable, Category = "UI|Layers")
	bool AddWidgetInstanceToLayer(FGameplayTag LayerTag, UCommonActivatableWidget* Widget);

	/** Pop the top widget from a specific UI layer */
	UFUNCTION(BlueprintCallable, Category = "UI|Layers")
	void PopWidgetFromLayer(FGameplayTag LayerTag);

	/** Pop a specific widget from its layer */
	UFUNCTION(BlueprintCallable, Category = "UI|Layers")
	void PopWidget(UCommonActivatableWidget* Widget);

	/** Check if a layer has any active widgets */
	UFUNCTION(BlueprintCallable, Category = "UI|Layers")
	bool IsLayerActive(FGameplayTag LayerTag) const;

protected:
	virtual void NativeOnInitialized() override;

	/** Get the widget stack for a given layer tag */
	UCommonActivatableWidgetStack* GetStackForLayer(FGameplayTag LayerTag) const;

	/** Register a layer stack with its gameplay tag */
	void RegisterLayer(FGameplayTag LayerTag, UCommonActivatableWidgetStack* Stack);

private:
	/** Map of layer tags to their corresponding widget stacks */
	UPROPERTY(Transient)
	TMap<FGameplayTag, TObjectPtr<UCommonActivatableWidgetStack>> LayerStacks;

protected:
	// These should be bound in the Blueprint widget
	// Stack order (bottom to top): Game < Overlay < Menu < Modal
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UCommonActivatableWidgetStack> Stack_Game;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UCommonActivatableWidgetStack> Stack_Overlay;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UCommonActivatableWidgetStack> Stack_Menu;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UCommonActivatableWidgetStack> Stack_Modal;
};
