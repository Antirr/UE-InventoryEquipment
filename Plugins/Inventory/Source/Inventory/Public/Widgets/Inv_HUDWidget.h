#pragma once

#include "CoreMinimal.h"
#include "CommonActivatableWidget.h"
#include "Input/CommonUIInputTypes.h"
#include "Inv_HUDWidget.generated.h"

class UInv_InfoMessage;
class UInv_InteractionVM;

/**
 * HUD Widget for displaying game information.
 * Uses CommonUI for layer management but does NOT take input.
 * The Game layer is passive - only Overlay/Menu/Modal layers should capture input.
 */
UCLASS()
class INVENTORY_API UInv_HUDWidget : public UCommonActivatableWidget
{
	GENERATED_BODY()

public:
	UInv_HUDWidget(const FObjectInitializer& ObjectInitializer);

	virtual void NativeOnInitialized() override;

	// ============================================
	// CommonActivatableWidget Overrides
	// ============================================

	/** Return nullptr - HUD doesn't want focus */
	virtual UWidget* NativeGetDesiredFocusTarget() const override { return nullptr; }

	/** Return Game mode - HUD should NOT capture input */
	virtual TOptional<FUIInputConfig> GetDesiredInputConfig() const override;

	// ============================================
	// Interaction ViewModel
	// ============================================

	/**
	 * Called by InteractionComponent to pass the InteractionVM.
	 * Implement in Blueprint to set up MVVM bindings.
	 */
	UFUNCTION(BlueprintImplementableEvent, Category = "HUD")
	void SetInteractionViewModel(UInv_InteractionVM* InViewModel);

	/** Get the InfoMessage child widget */
	UFUNCTION(BlueprintPure, Category = "HUD")
	UInv_InfoMessage* GetInfoMessage() const { return InfoMessage; }

protected:
	virtual void NativeOnActivated() override;
	virtual void NativeOnDeactivated() override;

public:
	UFUNCTION(BlueprintImplementableEvent, Category = "Inventory")
	void ShowPickupMessage(const FString& Message);

	UFUNCTION(BlueprintImplementableEvent, Category = "Inventory")
	void HidePickupMessage();

private:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UInv_InfoMessage> InfoMessage;

	UFUNCTION()
	void OnNoRoom();
};
