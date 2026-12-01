#include "EquipmentManagement/EquipActor/Inv_WeaponActorStatic.h"
#include "Components/StaticMeshComponent.h"
#include "Items/Fragments/Inv_ItemFragment.h"

AInv_WeaponActorStatic::AInv_WeaponActorStatic()
{
	// Create static mesh component
	StaticMeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("StaticMesh"));
	StaticMeshComponent->SetupAttachment(SceneRoot);
	StaticMeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	StaticMeshComponent->SetVisibility(true);
}

void AInv_WeaponActorStatic::SetMesh(const FInv_MeshFragment* MeshFragment)
{
	if (!MeshFragment)
	{
		ClearMesh();
		return;
	}

	// Check if this is a static mesh fragment
	if (!MeshFragment->UsesStaticMesh())
	{
		UE_LOG(LogTemp, Warning, TEXT("AInv_WeaponActorStatic::SetMesh - Fragment does not use static mesh"));
		return;
	}

	UStaticMesh* Mesh = MeshFragment->GetStaticMesh();
	SetStaticMesh(Mesh, MeshFragment->MeshOffset, MeshFragment->MeshScale);
}

void AInv_WeaponActorStatic::ClearMesh()
{
	if (StaticMeshComponent)
	{
		StaticMeshComponent->SetStaticMesh(nullptr);
		StaticMeshComponent->SetRelativeTransform(FTransform::Identity);
		StaticMeshComponent->SetRelativeScale3D(FVector::OneVector);
	}
}

UPrimitiveComponent* AInv_WeaponActorStatic::GetMeshComponent() const
{
	return StaticMeshComponent;
}

void AInv_WeaponActorStatic::SetStaticMesh(UStaticMesh* Mesh, const FTransform& Offset, FVector Scale)
{
	if (!StaticMeshComponent)
	{
		return;
	}

	StaticMeshComponent->SetStaticMesh(Mesh);
	StaticMeshComponent->SetRelativeTransform(Offset);
	StaticMeshComponent->SetRelativeScale3D(Scale);
}

void AInv_WeaponActorStatic::SetStaticMeshBP(UStaticMesh* Mesh, FTransform Offset, FVector Scale)
{
	SetStaticMesh(Mesh, Offset, Scale);
}
