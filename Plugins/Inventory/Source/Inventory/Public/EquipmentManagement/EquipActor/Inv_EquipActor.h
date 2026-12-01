#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"

#include "Inv_EquipActor.generated.h"

struct FInv_ItemManifest;
class UStaticMeshComponent;
class USkeletalMeshComponent;
class UStaticMesh;
class USkeletalMesh;
class UAnimationAsset;

/**
 * Base class for equipped actor visuals.
 * Use derived classes for specific mesh types:
 * - AInv_EquipActorStatic for static mesh equipment
 * - AInv_EquipActorSkeletal for skeletal mesh equipment
 */
UCLASS(BlueprintType, Blueprintable, Abstract)
class INVENTORY_API AInv_EquipActor : public AActor
{
	GENERATED_BODY()

public:
	AInv_EquipActor();

	FGameplayTag GetEquipmentType() const { return EquipmentType; }
	void SetEquipmentType(FGameplayTag Type) { EquipmentType = Type; }

	/** Initialize mesh from item manifest. Called after spawning. */
	virtual void InitializeFromManifest(const FInv_ItemManifest& Manifest) {}

	/** Get the mesh component for effects/highlighting */
	virtual UPrimitiveComponent* GetMeshComponent() const { return nullptr; }

protected:
	/** Root scene component */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> SceneRoot;

private:
	UPROPERTY(EditAnywhere, Category = "Inventory")
	FGameplayTag EquipmentType;
};

/**
 * Equipped actor using a static mesh.
 * Reads mesh from FInv_StaticMeshEquipmentFragment in the item manifest.
 */
UCLASS(BlueprintType, Blueprintable)
class INVENTORY_API AInv_EquipActorStatic : public AInv_EquipActor
{
	GENERATED_BODY()

public:
	AInv_EquipActorStatic();

	virtual void InitializeFromManifest(const FInv_ItemManifest& Manifest) override;
	virtual UPrimitiveComponent* GetMeshComponent() const override;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> StaticMeshComponent;
};

/**
 * Equipped actor using a skeletal mesh.
 * Reads mesh from FInv_SkeletalMeshEquipmentFragment in the item manifest.
 */
UCLASS(BlueprintType, Blueprintable)
class INVENTORY_API AInv_EquipActorSkeletal : public AInv_EquipActor
{
	GENERATED_BODY()

public:
	AInv_EquipActorSkeletal();

	virtual void InitializeFromManifest(const FInv_ItemManifest& Manifest) override;
	virtual UPrimitiveComponent* GetMeshComponent() const override;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USkeletalMeshComponent> SkeletalMeshComponent;
};
