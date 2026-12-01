#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Inv_DynamicFragmentTickManager.generated.h"

class UInv_DynamicFragment;

/**
 * World subsystem that centrally manages ticking for all dynamic fragments.
 * Fragments register/unregister themselves, and this manager ticks them efficiently.
 * Works for both inventory items and world item actors.
 */
UCLASS()
class INVENTORY_API UInv_DynamicFragmentTickManager : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	/** Get the tick manager for a given world */
	static UInv_DynamicFragmentTickManager* Get(const UWorld* World);

	/** Register a fragment to receive tick updates */
	void RegisterFragment(UInv_DynamicFragment* Fragment);

	/** Unregister a fragment from tick updates */
	void UnregisterFragment(UInv_DynamicFragment* Fragment);

	/** Check if a fragment is registered */
	bool IsFragmentRegistered(UInv_DynamicFragment* Fragment) const;

	/** Get number of registered fragments (for debugging) */
	int32 GetRegisteredFragmentCount() const { return RegisteredFragments.Num(); }

	// UTickableWorldSubsystem interface
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual bool IsTickable() const override { return !RegisteredFragments.IsEmpty(); }
	virtual bool IsTickableInEditor() const override { return false; }

protected:
	virtual void Deinitialize() override;

private:
	/** All registered dynamic fragments */
	UPROPERTY()
	TSet<TObjectPtr<UInv_DynamicFragment>> RegisteredFragments;

	/** Fragments pending removal (to avoid modifying set during iteration) */
	TArray<TObjectPtr<UInv_DynamicFragment>> PendingRemoval;
};
