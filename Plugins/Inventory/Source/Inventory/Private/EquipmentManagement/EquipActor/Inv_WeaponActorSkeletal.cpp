#include "EquipmentManagement/EquipActor/Inv_WeaponActorSkeletal.h"
#include "Components/SkeletalMeshComponent.h"
#include "Items/Fragments/Inv_ItemFragment.h"
#include "Animation/AnimationAsset.h"

AInv_WeaponActorSkeletal::AInv_WeaponActorSkeletal()
{
	// Create skeletal mesh component
	SkeletalMeshComponent = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("SkeletalMesh"));
	SkeletalMeshComponent->SetupAttachment(SceneRoot);
	SkeletalMeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SkeletalMeshComponent->SetVisibility(true);
}

void AInv_WeaponActorSkeletal::SetMesh(const FInv_MeshFragment* MeshFragment)
{
	if (!MeshFragment)
	{
		ClearMesh();
		return;
	}

	// Check if this is a skeletal mesh fragment
	if (!MeshFragment->UsesSkeletalMesh())
	{
		UE_LOG(LogTemp, Warning, TEXT("AInv_WeaponActorSkeletal::SetMesh - Fragment does not use skeletal mesh"));
		return;
	}

	USkeletalMesh* Mesh = MeshFragment->GetSkeletalMesh();
	UAnimationAsset* IdleAnim = MeshFragment->GetIdleAnimation();
	SetSkeletalMesh(Mesh, IdleAnim, MeshFragment->MeshOffset, MeshFragment->MeshScale);
}

void AInv_WeaponActorSkeletal::ClearMesh()
{
	StopAnimation();

	if (SkeletalMeshComponent)
	{
		SkeletalMeshComponent->SetSkeletalMesh(nullptr);
		SkeletalMeshComponent->SetRelativeTransform(FTransform::Identity);
		SkeletalMeshComponent->SetRelativeScale3D(FVector::OneVector);
	}

	CurrentIdleAnimation = nullptr;
}

UPrimitiveComponent* AInv_WeaponActorSkeletal::GetMeshComponent() const
{
	return SkeletalMeshComponent;
}

void AInv_WeaponActorSkeletal::Activate()
{
	Super::Activate();

	// Start playing idle animation if set
	PlayIdleAnimation();
}

void AInv_WeaponActorSkeletal::Deactivate()
{
	// Stop animation before deactivating
	StopAnimation();

	Super::Deactivate();
}

void AInv_WeaponActorSkeletal::SetSkeletalMesh(USkeletalMesh* Mesh, UAnimationAsset* IdleAnim,
											   const FTransform& Offset, FVector Scale)
{
	if (!SkeletalMeshComponent)
	{
		return;
	}

	SkeletalMeshComponent->SetSkeletalMesh(Mesh);
	SkeletalMeshComponent->SetRelativeTransform(Offset);
	SkeletalMeshComponent->SetRelativeScale3D(Scale);

	CurrentIdleAnimation = IdleAnim;

	// If we're active, start playing the idle animation
	if (bIsActive)
	{
		PlayIdleAnimation();
	}
}

void AInv_WeaponActorSkeletal::PlayIdleAnimation()
{
	if (!SkeletalMeshComponent || !CurrentIdleAnimation)
	{
		return;
	}

	SkeletalMeshComponent->PlayAnimation(CurrentIdleAnimation, true);
}

void AInv_WeaponActorSkeletal::StopAnimation()
{
	if (SkeletalMeshComponent)
	{
		SkeletalMeshComponent->Stop();
	}
}

void AInv_WeaponActorSkeletal::SetIdleAnimation(UAnimationAsset* InIdleAnimation)
{
	CurrentIdleAnimation = InIdleAnimation;

	// If we're active, update the playing animation
	if (bIsActive && CurrentIdleAnimation)
	{
		PlayIdleAnimation();
	}
}

void AInv_WeaponActorSkeletal::SetSkeletalMeshBP(USkeletalMesh* Mesh, UAnimationAsset* IdleAnim, FTransform Offset, FVector Scale)
{
	SetSkeletalMesh(Mesh, IdleAnim, Offset, Scale);
}
