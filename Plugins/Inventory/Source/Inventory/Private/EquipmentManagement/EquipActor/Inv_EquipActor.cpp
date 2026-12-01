#include "EquipmentManagement/EquipActor/Inv_EquipActor.h"
#include "Items/Manifest/Inv_ItemManifest.h"
#include "Items/Fragments/Inv_ItemFragment.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/SkeletalMesh.h"
#include "Animation/AnimationAsset.h"

// ============================================
// AInv_EquipActor (Base)
// ============================================

AInv_EquipActor::AInv_EquipActor()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;

	// Create root component
	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);
}

// ============================================
// AInv_EquipActorStatic
// ============================================

AInv_EquipActorStatic::AInv_EquipActorStatic()
{
	StaticMeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("StaticMeshComponent"));
	StaticMeshComponent->SetupAttachment(SceneRoot);
}

void AInv_EquipActorStatic::InitializeFromManifest(const FInv_ItemManifest& Manifest)
{
	if (!StaticMeshComponent)
	{
		return;
	}

	const FInv_StaticMeshFragment* MeshFragment = Manifest.GetFragmentOfType<FInv_StaticMeshFragment>();
	if (!MeshFragment)
	{
		UE_LOG(LogTemp, Warning, TEXT("EquipActorStatic: No StaticMeshFragment in manifest for %s"), *GetName());
		return;
	}

	UStaticMesh* Mesh = MeshFragment->GetStaticMesh();
	if (Mesh)
	{
		UE_LOG(LogTemp, Log, TEXT("EquipActorStatic: Setting mesh %s for %s"), *Mesh->GetName(), *GetName());
		StaticMeshComponent->SetStaticMesh(Mesh);
		StaticMeshComponent->SetRelativeTransform(MeshFragment->MeshOffset);
		StaticMeshComponent->SetRelativeScale3D(MeshFragment->MeshScale);
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("EquipActorStatic: StaticMeshFragment has null mesh for %s"), *GetName());
	}
}

UPrimitiveComponent* AInv_EquipActorStatic::GetMeshComponent() const
{
	return StaticMeshComponent;
}

// ============================================
// AInv_EquipActorSkeletal
// ============================================

AInv_EquipActorSkeletal::AInv_EquipActorSkeletal()
{
	SkeletalMeshComponent = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("SkeletalMeshComponent"));
	SkeletalMeshComponent->SetupAttachment(SceneRoot);
}

void AInv_EquipActorSkeletal::InitializeFromManifest(const FInv_ItemManifest& Manifest)
{
	if (!SkeletalMeshComponent)
	{
		return;
	}

	const FInv_SkeletalMeshFragment* MeshFragment = Manifest.GetFragmentOfType<FInv_SkeletalMeshFragment>();
	if (!MeshFragment)
	{
		UE_LOG(LogTemp, Warning, TEXT("EquipActorSkeletal: No SkeletalMeshFragment in manifest for %s"), *GetName());
		return;
	}

	USkeletalMesh* Mesh = MeshFragment->GetSkeletalMesh();
	if (Mesh)
	{
		UE_LOG(LogTemp, Log, TEXT("EquipActorSkeletal: Setting mesh %s for %s"), *Mesh->GetName(), *GetName());
		SkeletalMeshComponent->SetSkeletalMesh(Mesh);
		SkeletalMeshComponent->SetRelativeTransform(MeshFragment->MeshOffset);
		SkeletalMeshComponent->SetRelativeScale3D(MeshFragment->MeshScale);

		// Set idle animation if specified
		UAnimationAsset* IdleAnim = MeshFragment->GetIdleAnimation();
		if (IdleAnim)
		{
			UE_LOG(LogTemp, Log, TEXT("EquipActorSkeletal: Playing idle animation %s for %s"), *IdleAnim->GetName(), *GetName());
			SkeletalMeshComponent->PlayAnimation(IdleAnim, true);
		}
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("EquipActorSkeletal: SkeletalMeshFragment has null mesh for %s"), *GetName());
	}
}

UPrimitiveComponent* AInv_EquipActorSkeletal::GetMeshComponent() const
{
	return SkeletalMeshComponent;
}