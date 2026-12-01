#include "EquipmentManagement/EquipActor/Inv_WeaponActorBase.h"
#include "Components/SkeletalMeshComponent.h"
#include "TimerManager.h"
#include "EquipmentManagement/Inv_EquipmentComponent.h"

AInv_WeaponActorBase::AInv_WeaponActorBase()
{
	PrimaryActorTick.bCanEverTick = false;
	PrimaryActorTick.bStartWithTickEnabled = false;

	// Create root component
	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	// Start deactivated
	bIsActive = false;
	SetActorHiddenInGame(true);
	SetActorEnableCollision(false);
}

void AInv_WeaponActorBase::Activate()
{
	if (bIsActive)
	{
		return;
	}

	bIsActive = true;

	// Cancel any pending destroy timer
	CancelIdleDestroyTimer();

	// Enable visibility and collision
	SetActorHiddenInGame(false);
	SetActorEnableCollision(true);

	// Enable tick if needed
	SetActorTickEnabled(true);
}

void AInv_WeaponActorBase::Deactivate()
{
	if (!bIsActive)
	{
		return;
	}

	bIsActive = false;

	// Disable visibility and collision
	SetActorHiddenInGame(true);
	SetActorEnableCollision(false);

	// Disable tick
	SetActorTickEnabled(false);
}

void AInv_WeaponActorBase::AttachToSocket(USkeletalMeshComponent* TargetMesh, FName SocketName)
{
	if (!IsValid(TargetMesh))
	{
		return;
	}

	CurrentSocket = SocketName;

	// Attach to the socket
	AttachToComponent(
		TargetMesh,
		FAttachmentTransformRules::SnapToTargetNotIncludingScale,
		SocketName
	);
}

void AInv_WeaponActorBase::DetachFromParent()
{
	DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	CurrentSocket = NAME_None;
}

void AInv_WeaponActorBase::StartIdleDestroyTimer(float Delay)
{
	if (Delay <= 0.f)
	{
		// No timer if delay is 0 or negative
		return;
	}

	// Cancel any existing timer
	CancelIdleDestroyTimer();

	// Start new timer
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(
			IdleDestroyTimerHandle,
			this,
			&AInv_WeaponActorBase::OnIdleDestroyTimeout,
			Delay,
			false // Don't loop
		);
	}
}

void AInv_WeaponActorBase::CancelIdleDestroyTimer()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(IdleDestroyTimerHandle);
	}
}

bool AInv_WeaponActorBase::IsIdleDestroyTimerActive() const
{
	if (const UWorld* World = GetWorld())
	{
		return World->GetTimerManager().IsTimerActive(IdleDestroyTimerHandle);
	}
	return false;
}

void AInv_WeaponActorBase::SetOwningEquipmentComponent(UInv_EquipmentComponent* InOwner)
{
	OwningEquipmentComponent = InOwner;
}

void AInv_WeaponActorBase::OnIdleDestroyTimeout()
{
	// Broadcast to equipment component so it can remove from pool
	OnIdleTimeout.Broadcast(this);

	// Destroy self
	Destroy();
}
