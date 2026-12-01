#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "Inv_Interactable.generated.h"

class APlayerController;

UINTERFACE(MinimalAPI, Blueprintable)
class UInv_Interactable : public UInterface
{
	GENERATED_BODY()
};

/**
 * Interface for objects that can be interacted with.
 * Implement this on actors or components that should respond to player interaction.
 */
class INVENTORY_API IInv_Interactable
{
	GENERATED_BODY()

public:
	/**
	 * Called when the player interacts with this object.
	 * @param Interactor The player controller performing the interaction
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "Interaction")
	void Interact(APlayerController* Interactor);

	/**
	 * Get the display message shown to the player when looking at this interactable.
	 * @return Text to display in HUD
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "Interaction")
	FText GetInteractionMessage() const;

	/**
	 * Check if this object can currently be interacted with.
	 * @param Interactor The player controller attempting to interact
	 * @return True if interaction is allowed
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "Interaction")
	bool CanInteract(APlayerController* Interactor) const;
};
