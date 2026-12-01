#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "Inv_PlayerController.generated.h"

class UInv_PlayerInventoryComponent;
class UInv_InteractionComponent;
class UInputMappingContext;

/**
 * Player controller with inventory and interaction support.
 * Components are added via Blueprint and found dynamically in BeginPlay:
 * - PlayerInventoryComponent: inventory management and UI toggle (handles its own input)
 * - InteractionComponent: world object interaction
 */
UCLASS()
class INVENTORY_API AInv_PlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	/** Get the interaction component (found in BeginPlay) */
	UFUNCTION(BlueprintPure, Category = "Interaction")
	UInv_InteractionComponent* GetInteractionComponent() const { return InteractionComponent.Get(); }

	/** Get the player inventory component (found in BeginPlay) */
	UFUNCTION(BlueprintPure, Category = "Inventory")
	UInv_PlayerInventoryComponent* GetPlayerInventoryComponent() const { return PlayerInventoryComponent.Get(); }

protected:
	virtual void BeginPlay() override;

private:
	/** Find components added via Blueprint */
	void FindComponents();

	/** Create HUD widget via UIManagerSubsystem */
	void CreateHUDWidget();

	/** Reference to the interaction component (found in BeginPlay) */
	UPROPERTY(Transient)
	TWeakObjectPtr<UInv_InteractionComponent> InteractionComponent;

	/** Reference to the player's inventory component (found in BeginPlay) */
	UPROPERTY(Transient)
	TWeakObjectPtr<UInv_PlayerInventoryComponent> PlayerInventoryComponent;

	/** Input mapping contexts to add on BeginPlay */
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TArray<TObjectPtr<UInputMappingContext>> DefaultIMCs;
};
