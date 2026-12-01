#pragma once

#include "CoreMinimal.h"
#include "EquipmentManagement/EquipActor/Inv_WeaponActorBase.h"
#include "Inv_WeaponActorSkeletal.generated.h"

class USkeletalMeshComponent;
class USkeletalMesh;
class UAnimationAsset;

/**
 * Weapon actor using a skeletal mesh.
 * Used for animated weapons (bows, staffs with particles, etc).
 *
 * Part of the weapon actor pool - spawned on demand, reused, and destroyed after idle.
 */
UCLASS(BlueprintType, Blueprintable)
class INVENTORY_API AInv_WeaponActorSkeletal : public AInv_WeaponActorBase
{
	GENERATED_BODY()

public:
	AInv_WeaponActorSkeletal();

	// ============================================
	// Mesh Interface Implementation
	// ============================================

	virtual void SetMesh(const FInv_MeshFragment* MeshFragment) override;
	virtual void ClearMesh() override;
	virtual UPrimitiveComponent* GetMeshComponent() const override;

	// ============================================
	// Activation Override
	// ============================================

	virtual void Activate() override;
	virtual void Deactivate() override;

	// ============================================
	// Direct Mesh Control
	// ============================================

	/**
	 * Set the skeletal mesh directly.
	 * @param Mesh The skeletal mesh to display
	 * @param IdleAnim Optional idle animation to play
	 * @param Offset Optional transform offset
	 * @param Scale Optional scale multiplier
	 */
	void SetSkeletalMesh(USkeletalMesh* Mesh, UAnimationAsset* IdleAnim = nullptr,
						 const FTransform& Offset = FTransform::Identity, FVector Scale = FVector::OneVector);

	/** Blueprint-callable version with explicit parameters */
	UFUNCTION(BlueprintCallable, Category = "WeaponActor|Mesh")
	void SetSkeletalMeshBP(USkeletalMesh* Mesh, UAnimationAsset* IdleAnim, FTransform Offset, FVector Scale);

	/** Get the skeletal mesh component */
	UFUNCTION(BlueprintPure, Category = "WeaponActor|Mesh")
	USkeletalMeshComponent* GetSkeletalMeshComponent() const { return SkeletalMeshComponent; }

	// ============================================
	// Animation
	// ============================================

	/** Play the idle animation (if set) */
	UFUNCTION(BlueprintCallable, Category = "WeaponActor|Animation")
	void PlayIdleAnimation();

	/** Stop any playing animation */
	UFUNCTION(BlueprintCallable, Category = "WeaponActor|Animation")
	void StopAnimation();

	/** Set the idle animation to play */
	UFUNCTION(BlueprintCallable, Category = "WeaponActor|Animation")
	void SetIdleAnimation(UAnimationAsset* InIdleAnimation);

protected:
	/** Skeletal mesh component for the weapon */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USkeletalMeshComponent> SkeletalMeshComponent;

	/** Current idle animation */
	UPROPERTY(BlueprintReadOnly, Category = "Animation")
	TObjectPtr<UAnimationAsset> CurrentIdleAnimation;
};
