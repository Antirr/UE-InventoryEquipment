#pragma once

#include "CoreMinimal.h"
#include "UObject/NoExportTypes.h"
#include "GameplayTagContainer.h"
#include "Items/Fragments/Inv_FragmentTags.h"
#include "Items/Fragments/Inv_ItemDynamicFragmentDefinitions.h"
#include "Inv_ItemDynamicFragment.generated.h"

class UInv_FragmentVM;


// ============================================
// Base Dynamic Fragment UObject (Runtime)
// ============================================

/**
 * Base class for UObject-based fragments that mutate at runtime.
 * Provides delegate support, stable references, and replication.
 */
UCLASS(Abstract, BlueprintType)
class INVENTORY_API UInv_DynamicFragment : public UObject
{
	GENERATED_BODY()

public:
	/** Get the fragment tag for identification */
	UFUNCTION(BlueprintPure, Category = "Fragment")
	FGameplayTag GetFragmentTag() const { return FragmentTag; }

	/** Set the fragment tag */
	void SetFragmentTag(const FGameplayTag& InTag) { FragmentTag = InTag; }

	/** Called when the fragment is first manifested onto an item */
	virtual void OnManifest();

	/**
	 * Copy runtime state from another dynamic fragment of the same type.
	 * Used when splitting stacks to preserve timer/durability state.
	 * @param SourceFragment The fragment to copy state from (guaranteed same class)
	 */
	virtual void CopyRuntimeStateFrom(const UInv_DynamicFragment* SourceFragment) {}

	/** Called by tick manager if ShouldTick() returns true */
	virtual void Tick(float DeltaTime) {}

	/** Whether this fragment should tick */
	virtual bool ShouldTick() const { return false; }

	/** Whether this fragment type uses the tick manager */
	virtual bool UseTickManager() const { return false; }

	/** Create and configure a ViewModel for this fragment */
	virtual UInv_FragmentVM* CreateFragmentVM(UObject* Outer) { return nullptr; }

	// UObject interface
	virtual bool IsSupportedForNetworking() const override { return true; }
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginDestroy() override;

protected:
	UPROPERTY(Replicated)
	FGameplayTag FragmentTag;

	void RegisterWithTickManager();
	void UnregisterFromTickManager();
};


// ============================================
// Tick Fragment UObject (Runtime)
// ============================================

/** Broadcast on each tick period */
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnFragmentTick);

/**
 * Runtime tick fragment - receives periodic updates via tick manager.
 */
UCLASS(BlueprintType)
class INVENTORY_API UInv_TickFragment : public UInv_DynamicFragment
{
	GENERATED_BODY()

public:
	/** Broadcast every tick period - VMs subscribe to this */
	UPROPERTY(BlueprintAssignable, Category = "Tick")
	FOnFragmentTick OnTick;

	/** Enable or disable ticking */
	UFUNCTION(BlueprintCallable, Category = "Tick")
	void SetShouldTick(bool bEnabled);

	UFUNCTION(BlueprintPure, Category = "Tick")
	bool GetShouldTick() const { return bShouldTick; }

	UFUNCTION(BlueprintPure, Category = "Tick")
	float GetTickPeriod() const { return TickPeriod; }

	// UInv_DynamicFragment interface
	virtual void Tick(float DeltaTime) override;
	virtual bool ShouldTick() const override { return bShouldTick; }
	virtual bool UseTickManager() const override { return true; }
	virtual void CopyRuntimeStateFrom(const UInv_DynamicFragment* SourceFragment) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	UPROPERTY(Replicated)
	bool bShouldTick = true;

	UPROPERTY(Replicated)
	float TickPeriod = 0.2f;

	float TimeSinceLastTick = 0.0f;

	/** Called when tick period elapses - override in derived classes */
	virtual void OnTickPeriodElapsed();

	friend struct FInv_TickFragmentDef;
};


// ============================================
// Timer Fragment UObject (Runtime)
// ============================================

/** Broadcast when timer reaches zero */
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnTimerComplete);

/**
 * Runtime timer fragment - countdown timer with completion callback.
 */
UCLASS(BlueprintType)
class INVENTORY_API UInv_TimerFragment : public UInv_TickFragment
{
	GENERATED_BODY()

public:
	/** Broadcast when timer reaches zero */
	UPROPERTY(BlueprintAssignable, Category = "Timer")
	FOnTimerComplete OnComplete;

	/** Start the timer */
	UFUNCTION(BlueprintCallable, Category = "Timer")
	void StartTimer();

	/** Pause the timer */
	UFUNCTION(BlueprintCallable, Category = "Timer")
	void PauseTimer();

	/** Reset timer to full duration */
	UFUNCTION(BlueprintCallable, Category = "Timer")
	void ResetTimer();

	/** Set a new duration (also resets remaining time) */
	UFUNCTION(BlueprintCallable, Category = "Timer")
	void SetDuration(float NewDuration);

	UFUNCTION(BlueprintPure, Category = "Timer")
	float GetDuration() const { return Duration; }

	UFUNCTION(BlueprintPure, Category = "Timer")
	float GetRemainingTime() const { return RemainingTime; }

	UFUNCTION(BlueprintPure, Category = "Timer")
	float GetProgress() const { return Duration > 0.0f ? 1.0f - (RemainingTime / Duration) : 1.0f; }

	UFUNCTION(BlueprintPure, Category = "Timer")
	bool IsRunning() const { return bIsRunning; }

	// UInv_DynamicFragment interface
	virtual void OnManifest() override;
	virtual bool ShouldTick() const override { return bShouldTick && bIsRunning; }
	virtual void CopyRuntimeStateFrom(const UInv_DynamicFragment* SourceFragment) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual UInv_FragmentVM* CreateFragmentVM(UObject* Outer) override;

protected:
	UPROPERTY(Replicated)
	float Duration = 60.0f;

	UPROPERTY(Replicated)
	float RemainingTime = 60.0f;

	UPROPERTY(Replicated)
	bool bIsRunning = false;

	UPROPERTY(Replicated)
	bool bLooping = false;

	bool bAutoStart = false;

	virtual void OnTickPeriodElapsed() override;
	virtual void OnTimerComplete();

	friend struct FInv_TimerFragmentDef;
};


// ============================================
// Perishable Fragment UObject (Runtime)
// ============================================

/**
 * Runtime perishable fragment - items that decay/spoil over time.
 */
UCLASS(BlueprintType)
class INVENTORY_API UInv_PerishableFragment : public UInv_TimerFragment
{
	GENERATED_BODY()

public:
	/** Get freshness as 0-1 (1 = fresh, 0 = spoiled) */
	UFUNCTION(BlueprintPure, Category = "Perishable")
	float GetFreshness() const { return GetRemainingTime() / FMath::Max(GetDuration(), 0.001f); }

	UFUNCTION(BlueprintPure, Category = "Perishable")
	bool IsSpoiled() const { return bIsSpoiled; }

	UFUNCTION(BlueprintPure, Category = "Perishable")
	EInv_SpoilBehavior GetSpoilBehavior() const { return SpoilBehavior; }

	// UInv_DynamicFragment interface
	virtual void CopyRuntimeStateFrom(const UInv_DynamicFragment* SourceFragment) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	UPROPERTY(Replicated)
	EInv_SpoilBehavior SpoilBehavior = EInv_SpoilBehavior::MarkSpoiled;

	UPROPERTY(Replicated)
	FGameplayTag SpoiledItemType;

	UPROPERTY(Replicated)
	bool bIsSpoiled = false;

	virtual void OnTimerComplete() override;

	friend struct FInv_PerishableFragmentDef;
};

