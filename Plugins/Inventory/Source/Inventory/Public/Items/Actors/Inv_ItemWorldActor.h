#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interaction/Inv_Highlightable.h"
#include "Inv_ItemWorldActor.generated.h"

class UInv_ItemComponent;
class UStaticMeshComponent;
class USkeletalMeshComponent;
class UStaticMesh;
class USkeletalMesh;
class UAnimationAsset;
struct FInv_MeshFragment;
struct FInv_ItemManifest;

/**
 * Base world actor for items. Use the derived classes:
 * - AInv_ItemWorldActorStatic for static mesh items
 * - AInv_ItemWorldActorSkeletal for skeletal mesh items
 *
 * Blueprint Setup:
 * 1. Create a Blueprint inheriting from the appropriate derived class
 * 2. Set ItemDataHandle to reference a DataTable row (for editor preview and runtime init)
 * 3. Optionally set HighlightMaterial for hover effects
 *
 * The actor will automatically create and configure an ItemComponent at runtime.
 */
UCLASS(BlueprintType, Blueprintable, Abstract)
class INVENTORY_API AInv_ItemWorldActor : public AActor, public IInv_Highlightable
{
	GENERATED_BODY()

public:
	AInv_ItemWorldActor();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;

	// IInv_Highlightable
	virtual void Highlight_Implementation() override;
	virtual void UnHighlight_Implementation() override;

	/** Get the item component */
	UFUNCTION(BlueprintPure, Category = "Inventory")
	UInv_ItemComponent* GetItemComponent() const { return ItemComponent; }

	/** Refresh the mesh from current manifest data (called when manifest is set externally) */
	void RefreshMeshFromManifest() { SetupMeshFromManifest(); }

protected:
	/** ItemComponent - added in Blueprint, holds the ItemDataHandle */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UInv_ItemComponent> ItemComponent;

	/** Root scene component */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> SceneRoot;

	/** Highlight material to apply when hovering */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Highlight")
	TObjectPtr<UMaterialInterface> HighlightMaterial;

	/** Get the manifest for mesh setup (from DataTable in editor, from ItemComponent at runtime) */
	bool GetManifestForMeshSetup(FInv_ItemManifest& OutManifest) const;

	/** Override in derived classes to setup the specific mesh type */
	virtual void SetupMeshFromManifest() {}

	/** Override in derived classes to get the primitive component for highlighting */
	virtual UPrimitiveComponent* GetMeshComponent() const { return nullptr; }

#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
	virtual void BeginDestroy() override;

private:
	/** Handle DataTable modifications to update mesh preview */
	void OnDataTableModified(UObject* Object);
	FDelegateHandle DataTableChangedHandle;
#endif

private:
	/** Store original materials for unhighlight */
	TArray<TObjectPtr<UMaterialInterface>> OriginalMaterials;
};

/**
 * World actor for static mesh items.
 * Reads FInv_StaticMeshFragment from the ItemComponent's manifest.
 */
UCLASS(BlueprintType, Blueprintable)
class INVENTORY_API AInv_ItemWorldActorStatic : public AInv_ItemWorldActor
{
	GENERATED_BODY()

public:
	AInv_ItemWorldActorStatic();

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> StaticMeshComponent;

	virtual void SetupMeshFromManifest() override;
	virtual UPrimitiveComponent* GetMeshComponent() const override;
};

/**
 * World actor for skeletal mesh items.
 * Reads FInv_SkeletalMeshFragment from the ItemComponent's manifest.
 */
UCLASS(BlueprintType, Blueprintable)
class INVENTORY_API AInv_ItemWorldActorSkeletal : public AInv_ItemWorldActor
{
	GENERATED_BODY()

public:
	AInv_ItemWorldActorSkeletal();

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USkeletalMeshComponent> SkeletalMeshComponent;

	virtual void SetupMeshFromManifest() override;
	virtual UPrimitiveComponent* GetMeshComponent() const override;
};
