#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Inv_InteractionComponent.generated.h"

class UInputMappingContext;
class UInputAction;
class UInv_HUDWidget;
class UInv_InteractionVM;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnInteractableChanged, AActor*, NewInteractable);

/**
 * Component that handles player interaction via line tracing.
 * Add to PlayerController to enable interaction with IInteractable objects.
 *
 * Responsibilities:
 * - Line trace from screen center to detect interactables
 * - Manage highlight state on IHighlightable components
 * - Handle interact input and call IInteractable::Interact
 * - Update HUD with interaction messages (via HUDWidget's InfoMessage child)
 */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent), Blueprintable)
class INVENTORY_API UInv_InteractionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UInv_InteractionComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Perform interaction with the currently targeted actor */
	UFUNCTION(BlueprintCallable, Category = "Interaction")
	void Interact();

	/** Get the currently targeted actor (may be null) */
	UFUNCTION(BlueprintPure, Category = "Interaction")
	AActor* GetCurrentTarget() const { return CurrentTarget.Get(); }

	/** Get the interact input action */
	UFUNCTION(BlueprintPure, Category = "Interaction")
	UInputAction* GetInteractAction() const { return InteractAction; }

	/** Get the InteractionVM */
	UFUNCTION(BlueprintPure, Category = "Interaction")
	UInv_InteractionVM* GetInteractionVM() const { return InteractionVM; }

	/** Called when the targeted interactable changes */
	UPROPERTY(BlueprintAssignable, Category = "Interaction")
	FOnInteractableChanged OnInteractableChanged;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	/** Perform line trace and update target */
	void TraceForInteractable();

	/** Update highlight state when target changes */
	void UpdateHighlight(AActor* NewTarget, AActor* OldTarget);

	/** Update HUD message based on current target */
	void UpdateHUDMessage();

	/** Setup input bindings */
	void SetupInputBindings();

	/** Teardown input bindings */
	void TeardownInputBindings();

	/** Get owning player controller */
	APlayerController* GetPlayerController() const;

	/** Find HUD widget and pass it our InteractionVM */
	void WireUpToHUDWidget();

	/** Create the InteractionVM */
	void CreateInteractionVM();

	// ============================================
	// Configuration
	// ============================================

	/** Input mapping context for interaction */
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputMappingContext> InteractionIMC;

	/** Input action for interacting */
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> InteractAction;

	/** Length of the interaction line trace */
	UPROPERTY(EditDefaultsOnly, Category = "Interaction")
	float TraceLength = 350.f;

	/** Collision channel to trace against (ItemTrace = GameTraceChannel1) */
	UPROPERTY(EditDefaultsOnly, Category = "Interaction")
	TEnumAsByte<ECollisionChannel> TraceChannel = ECC_GameTraceChannel1;

	/** Enable debug drawing of the interaction trace */
	UPROPERTY(EditDefaultsOnly, Category = "Interaction|Debug")
	bool bDebugTrace = false;

	// ============================================
	// Runtime State
	// ============================================

	/** Currently targeted actor */
	UPROPERTY(Transient)
	TWeakObjectPtr<AActor> CurrentTarget;

	/** Previously targeted actor (for change detection) */
	UPROPERTY(Transient)
	TWeakObjectPtr<AActor> LastTarget;

	/** Cached reference to the HUD widget */
	UPROPERTY(Transient)
	TWeakObjectPtr<UInv_HUDWidget> CachedHUDWidget;

	/** ViewModel for interaction message (owned by this component) */
	UPROPERTY(Transient)
	TObjectPtr<UInv_InteractionVM> InteractionVM;

	/** Whether we've passed the VM to the HUD */
	UPROPERTY(Transient)
	bool bHUDWiredUp = false;
};
