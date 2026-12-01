#pragma once

#include "CoreMinimal.h"
#include "Components/SlateWrapperTypes.h"
#include "ViewModels/Inv_ViewModelBase.h"
#include "Inv_InteractionVM.generated.h"

class IInv_Interactable;

/**
 * ViewModel for interaction messages displayed when looking at interactable objects.
 * Holds a reference to the current interactable and derives text/visibility from it.
 */
UCLASS(BlueprintType)
class INVENTORY_API UInv_InteractionVM : public UInv_ViewModelBase
{
	GENERATED_BODY()

public:
	// ========================================
	// Field Notifies
	// ========================================

	/** The interaction message text (derived from current interactable) */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Interaction")
	FText Message;

	/** Visibility state (HitTestInvisible when has interactable, Collapsed otherwise) */
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Interaction")
	ESlateVisibility Visibility = ESlateVisibility::Collapsed;

	// ========================================
	// Methods
	// ========================================

	/** Set the current interactable. Updates Message and Visibility. */
	UFUNCTION(BlueprintCallable, Category = "Interaction")
	void SetInteractable(UObject* InInteractable);

	/** Clear the current interactable */
	UFUNCTION(BlueprintCallable, Category = "Interaction")
	void Clear();

	/** Check if we have a valid interactable */
	UFUNCTION(BlueprintPure, Category = "Interaction")
	bool HasInteractable() const { return Interactable.IsValid(); }

private:
	/** The current interactable object (implements IInv_Interactable) */
	TWeakObjectPtr<UObject> Interactable;
};
