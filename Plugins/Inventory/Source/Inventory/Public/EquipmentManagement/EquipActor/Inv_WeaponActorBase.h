#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Inv_WeaponActorBase.generated.h"

struct FInv_MeshFragment;
class USkeletalMeshComponent;
class UInv_EquipmentComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnWeaponActorIdleTimeout, AInv_WeaponActorBase*, Actor);

/**
 * Base class for pooled weapon actors.
 * Supports activation/deactivation for actor reuse and idle destroy timers.
 *
 * Weapon actors are spawned on-demand and pooled per character:
 * - Max 2 static mesh actors (for dual-wield static weapons)
 * - Max 2 skeletal mesh actors (for dual-wield skeletal weapons)
 *
 * Lifecycle:
 * 1. First equip -> AcquireActor() spawns async if pool empty
 * 2. Activate() -> Attaches to socket, enables visibility/tick
 * 3. Unequip -> Deactivate() -> Starts idle destroy timer
 * 4. Re-equip before timeout -> CancelIdleDestroyTimer(), Activate()
 * 5. Timeout expires -> OnIdleDestroyTimeout() destroys actor
 */
UCLASS(Abstract, BlueprintType)
class INVENTORY_API AInv_WeaponActorBase : public AActor
{
	GENERATED_BODY()

public:
	AInv_WeaponActorBase();

	// ============================================
	// Activation
	// ============================================

	/**
	 * Activate this weapon actor.
	 * Enables visibility, tick, and cancels any pending destroy timer.
	 */
	UFUNCTION(BlueprintCallable, Category = "WeaponActor")
	virtual void Activate();

	/**
	 * Deactivate this weapon actor.
	 * Disables visibility/tick and starts idle destroy timer.
	 */
	UFUNCTION(BlueprintCallable, Category = "WeaponActor")
	virtual void Deactivate();

	/** Check if this actor is currently active */
	UFUNCTION(BlueprintPure, Category = "WeaponActor")
	bool IsActive() const { return bIsActive; }

	// ============================================
	// Mesh Interface (implemented by subclasses)
	// ============================================

	/**
	 * Set the mesh from a mesh fragment.
	 * @param MeshFragment The mesh fragment containing mesh data
	 */
	virtual void SetMesh(const FInv_MeshFragment* MeshFragment) PURE_VIRTUAL(AInv_WeaponActorBase::SetMesh, );

	/** Clear the current mesh */
	virtual void ClearMesh() PURE_VIRTUAL(AInv_WeaponActorBase::ClearMesh, );

	/** Get the mesh component for effects/highlighting */
	virtual UPrimitiveComponent* GetMeshComponent() const PURE_VIRTUAL(AInv_WeaponActorBase::GetMeshComponent, return nullptr;);

	// ============================================
	// Socket Attachment
	// ============================================

	/**
	 * Attach this actor to a socket on a skeletal mesh.
	 * @param TargetMesh The skeletal mesh to attach to
	 * @param SocketName Name of the socket to attach to
	 */
	UFUNCTION(BlueprintCallable, Category = "WeaponActor")
	void AttachToSocket(USkeletalMeshComponent* TargetMesh, FName SocketName);

	/**
	 * Detach from current parent.
	 */
	UFUNCTION(BlueprintCallable, Category = "WeaponActor")
	void DetachFromParent();

	// ============================================
	// Idle Destroy Timer
	// ============================================

	/**
	 * Start the idle destroy timer.
	 * @param Delay Time in seconds before destruction (default 300s = 5 min)
	 */
	UFUNCTION(BlueprintCallable, Category = "WeaponActor")
	void StartIdleDestroyTimer(float Delay = 300.f);

	/** Cancel any pending idle destroy timer */
	UFUNCTION(BlueprintCallable, Category = "WeaponActor")
	void CancelIdleDestroyTimer();

	/** Check if idle destroy timer is active */
	UFUNCTION(BlueprintPure, Category = "WeaponActor")
	bool IsIdleDestroyTimerActive() const;

	// ============================================
	// Events
	// ============================================

	/** Called when idle destroy timer expires. Bound by EquipmentComponent. */
	UPROPERTY(BlueprintAssignable, Category = "WeaponActor|Events")
	FOnWeaponActorIdleTimeout OnIdleTimeout;

	// ============================================
	// Owner Tracking
	// ============================================

	/** Set the owning equipment component */
	void SetOwningEquipmentComponent(UInv_EquipmentComponent* InOwner);

	/** Get the owning equipment component */
	UInv_EquipmentComponent* GetOwningEquipmentComponent() const { return OwningEquipmentComponent.Get(); }

protected:
	/** Root scene component */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> SceneRoot;

	/** Current activation state */
	UPROPERTY(BlueprintReadOnly, Category = "WeaponActor")
	bool bIsActive = false;

	/** Current socket this actor is attached to */
	UPROPERTY(BlueprintReadOnly, Category = "WeaponActor")
	FName CurrentSocket;

	/** Weak reference to owning equipment component */
	TWeakObjectPtr<UInv_EquipmentComponent> OwningEquipmentComponent;

private:
	/** Timer handle for idle destroy */
	FTimerHandle IdleDestroyTimerHandle;

	/** Called when idle timer expires */
	void OnIdleDestroyTimeout();
};
