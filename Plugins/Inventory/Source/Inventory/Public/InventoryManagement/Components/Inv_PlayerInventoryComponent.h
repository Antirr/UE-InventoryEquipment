#pragma once

#include "CoreMinimal.h"
#include "InventoryManagement/Components/Inv_InventoryComponent.h"
#include "Inv_PlayerInventoryComponent.generated.h"

class UInputMappingContext;
class UInputAction;

/**
 * Player-specific inventory component with input handling.
 * Extends base InventoryComponent with toggle input action and IMC management.
 * Use this for player controllers, use base InventoryComponent for chests/NPCs.
 */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent), Blueprintable)
class INVENTORY_API UInv_PlayerInventoryComponent : public UInv_InventoryComponent
{
	GENERATED_BODY()

public:
	UInv_PlayerInventoryComponent();

	/** Toggle the inventory UI open/closed */
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void ToggleInventory();

	/** Get the toggle action for close key sync */
	UFUNCTION(BlueprintPure, Category = "Inventory")
	UInputAction* GetToggleInventoryAction() const { return ToggleInventoryAction; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	/** Input mapping context for inventory controls */
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputMappingContext> InventoryIMC;

	/** Input action for toggling inventory */
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> ToggleInventoryAction;

	/** Add IMC and bind input actions */
	void SetupInputBindings();

	/** Remove IMC and unbind input actions */
	void TeardownInputBindings();
};
