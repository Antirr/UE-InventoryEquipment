#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Inv_InfoMessage.generated.h"

class UTextBlock;
class UInv_InteractionVM;

/**
 * Widget for displaying interaction/info messages.
 * This is a child widget of HUDWidget, NOT pushed to a layer stack.
 *
 * Supports two modes:
 * 1. Direct SetMessage() with auto-hide timer (for pickup confirmations)
 * 2. ViewModel binding (for interaction prompts that update reactively via MVVM)
 */
UCLASS()
class INVENTORY_API UInv_InfoMessage : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeOnInitialized() override;

	/** Set the ViewModel for reactive updates */
	UFUNCTION(BlueprintCallable, Category = "UI")
	void SetViewModel(UInv_InteractionVM* InViewModel);

	/** Get the current ViewModel */
	UFUNCTION(BlueprintPure, Category = "UI")
	UInv_InteractionVM* GetViewModel() const { return InteractionVM; }

	/** Set message directly (with optional auto-hide timer) */
	UFUNCTION(BlueprintCallable, Category = "UI")
	void SetMessage(const FText& Message, bool bUseTimer = true);

	/** BP event for show animation */
	UFUNCTION(BlueprintImplementableEvent, Category = "UI")
	void MessageShow();

	/** BP event for hide animation */
	UFUNCTION(BlueprintImplementableEvent, Category = "UI")
	void MessageHide();

	/** Refresh widget from ViewModel state (call after VM properties change) */
	UFUNCTION(BlueprintCallable, Category = "UI")
	void RefreshFromViewModel();

protected:
	/** Called when the ViewModel's Message property changes */
	void OnMessageChanged();

	/** Called when the ViewModel's visibility changes */
	void OnVisibilityChanged();

private:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Text_Message;

	UPROPERTY(EditAnywhere, Category = "UI")
	float MessageLifeTime = 3.f;

	UPROPERTY(Transient)
	TObjectPtr<UInv_InteractionVM> InteractionVM;

	FTimerHandle MessageTimer;
	bool bIsMessageActive = false;
};
