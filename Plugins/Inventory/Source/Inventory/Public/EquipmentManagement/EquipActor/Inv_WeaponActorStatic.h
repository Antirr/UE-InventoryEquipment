#pragma once

#include "CoreMinimal.h"
#include "EquipmentManagement/EquipActor/Inv_WeaponActorBase.h"
#include "Inv_WeaponActorStatic.generated.h"

class UStaticMeshComponent;
class UStaticMesh;

/**
 * Weapon actor using a static mesh.
 * Used for most melee weapons, shields, and simple equipment.
 *
 * Part of the weapon actor pool - spawned on demand, reused, and destroyed after idle.
 */
UCLASS(BlueprintType, Blueprintable)
class INVENTORY_API AInv_WeaponActorStatic : public AInv_WeaponActorBase
{
	GENERATED_BODY()

public:
	AInv_WeaponActorStatic();

	// ============================================
	// Mesh Interface Implementation
	// ============================================

	virtual void SetMesh(const FInv_MeshFragment* MeshFragment) override;
	virtual void ClearMesh() override;
	virtual UPrimitiveComponent* GetMeshComponent() const override;

	// ============================================
	// Direct Mesh Control
	// ============================================

	/**
	 * Set the static mesh directly.
	 * @param Mesh The static mesh to display
	 * @param Offset Optional transform offset
	 * @param Scale Optional scale multiplier
	 */
	void SetStaticMesh(UStaticMesh* Mesh, const FTransform& Offset = FTransform::Identity, FVector Scale = FVector::OneVector);

	/** Blueprint-callable version with explicit parameters */
	UFUNCTION(BlueprintCallable, Category = "WeaponActor|Mesh")
	void SetStaticMeshBP(UStaticMesh* Mesh, FTransform Offset, FVector Scale);

	/** Get the static mesh component */
	UFUNCTION(BlueprintPure, Category = "WeaponActor|Mesh")
	UStaticMeshComponent* GetStaticMeshComponent() const { return StaticMeshComponent; }

protected:
	/** Static mesh component for the weapon */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> StaticMeshComponent;
};
