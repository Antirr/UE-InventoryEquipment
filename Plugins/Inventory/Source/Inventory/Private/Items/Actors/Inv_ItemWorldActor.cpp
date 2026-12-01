#include "Items/Actors/Inv_ItemWorldActor.h"
#include "Items/Components/Inv_ItemComponent.h"
#include "Items/Fragments/Inv_ItemFragment.h"
#include "Items/Manifest/Inv_ItemManifest.h"
#include "Items/Utils/Inv_ItemDataUtils.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/SkeletalMesh.h"
#include "Animation/AnimationAsset.h"

#if WITH_EDITOR
#include "Editor.h"
#endif

// ============================================
// AInv_ItemWorldActor (Base)
// ============================================

AInv_ItemWorldActor::AInv_ItemWorldActor()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;

	// Create root component
	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	// Note: ItemComponent should be added in Blueprint, not created here.
	// This allows Blueprints to configure their own ItemComponent with custom settings.
}

void AInv_ItemWorldActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

#if WITH_EDITOR
	// Subscribe to DataTable modifications to update mesh preview
	if (!DataTableChangedHandle.IsValid())
	{
		DataTableChangedHandle = FCoreUObjectDelegates::OnObjectModified.AddUObject(
			this, &AInv_ItemWorldActor::OnDataTableModified);
	}
#endif

	// Setup mesh from manifest (works in both editor and runtime)
	SetupMeshFromManifest();
}

void AInv_ItemWorldActor::BeginPlay()
{
	Super::BeginPlay();

	// Find ItemComponent added in Blueprint
	if (!ItemComponent)
	{
		ItemComponent = FindComponentByClass<UInv_ItemComponent>();
	}

	// Manifest fragments for world items (randomization, timers, etc.)
	// ItemComponent uses its own ItemDataHandle set in Blueprint
	if (ItemComponent && HasAuthority())
	{
		ItemComponent->ManifestFragments();
	}

	// Setup mesh again now that ItemComponent is initialized with manifest data
	SetupMeshFromManifest();
}

bool AInv_ItemWorldActor::GetManifestForMeshSetup(FInv_ItemManifest& OutManifest) const
{
	// Try to find ItemComponent if not cached
	UInv_ItemComponent* FoundComponent = ItemComponent;
	if (!FoundComponent)
	{
		FoundComponent = FindComponentByClass<UInv_ItemComponent>();
	}

	// At runtime, use ItemComponent's manifest if available and initialized
	if (FoundComponent && FoundComponent->GetItemManifest().GetFragments().Num() > 0)
	{
		UE_LOG(LogTemp, Log, TEXT("GetManifestForMeshSetup: Using ItemComponent manifest for %s (%d fragments)"),
			*GetName(), FoundComponent->GetItemManifest().GetFragments().Num());
		OutManifest = FoundComponent->GetItemManifest();
		return true;
	}

	// Use ItemComponent's handle as the source of truth
	if (!FoundComponent)
	{
		UE_LOG(LogTemp, Warning, TEXT("GetManifestForMeshSetup: No ItemComponent found for %s"), *GetName());
		return false;
	}
	const FDataTableRowHandle& HandleToUse = FoundComponent->GetItemDataHandle();

	// In editor or before BeginPlay, read directly from DataTable
	UE_LOG(LogTemp, Log, TEXT("GetManifestForMeshSetup: Reading from DataTable for %s (DataTable: %s, Row: %s)"),
		*GetName(),
		HandleToUse.DataTable ? *HandleToUse.DataTable->GetName() : TEXT("null"),
		*HandleToUse.RowName.ToString());
	return UInv_ItemDataUtils::GetMergedManifestFromHandle(HandleToUse, OutManifest);
}

void AInv_ItemWorldActor::Highlight_Implementation()
{
	if (!HighlightMaterial)
	{
		return;
	}

	UPrimitiveComponent* MeshComp = GetMeshComponent();
	if (!MeshComp)
	{
		return;
	}

	// Store original materials and apply highlight
	OriginalMaterials.Empty();
	for (int32 i = 0; i < MeshComp->GetNumMaterials(); ++i)
	{
		OriginalMaterials.Add(MeshComp->GetMaterial(i));
		MeshComp->SetMaterial(i, HighlightMaterial);
	}
}

void AInv_ItemWorldActor::UnHighlight_Implementation()
{
	UPrimitiveComponent* MeshComp = GetMeshComponent();
	if (!MeshComp)
	{
		return;
	}

	// Restore original materials
	for (int32 i = 0; i < OriginalMaterials.Num() && i < MeshComp->GetNumMaterials(); ++i)
	{
		MeshComp->SetMaterial(i, OriginalMaterials[i]);
	}

	OriginalMaterials.Empty();
}

#if WITH_EDITOR
void AInv_ItemWorldActor::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	const FName ChangedPropertyName = PropertyChangedEvent.Property ? PropertyChangedEvent.Property->GetFName() : NAME_None;

	// Update mesh when ItemComponent's DataTableRowHandle changes
	if (ChangedPropertyName == GET_MEMBER_NAME_CHECKED(FDataTableRowHandle, RowName) ||
		ChangedPropertyName == GET_MEMBER_NAME_CHECKED(FDataTableRowHandle, DataTable))
	{
		SetupMeshFromManifest();
	}
}

void AInv_ItemWorldActor::BeginDestroy()
{
	// Unsubscribe from DataTable modifications
	if (DataTableChangedHandle.IsValid())
	{
		FCoreUObjectDelegates::OnObjectModified.Remove(DataTableChangedHandle);
		DataTableChangedHandle.Reset();
	}

	Super::BeginDestroy();
}

void AInv_ItemWorldActor::OnDataTableModified(UObject* Object)
{
	// Check if the modified object is the DataTable we're referencing
	UInv_ItemComponent* FoundComponent = ItemComponent;
	if (!FoundComponent)
	{
		FoundComponent = FindComponentByClass<UInv_ItemComponent>();
	}

	if (!FoundComponent)
	{
		return;
	}

	const FDataTableRowHandle& Handle = FoundComponent->GetItemDataHandle();
	if (Handle.DataTable && Handle.DataTable == Object)
	{
		// Defer the update to next tick to ensure DataTable values are fully committed
		// Use GEditor's timer for editor context (no game world running)
		if (GEditor)
		{
			GEditor->GetTimerManager()->SetTimerForNextTick([WeakThis = TWeakObjectPtr<AInv_ItemWorldActor>(this)]()
			{
				if (WeakThis.IsValid())
				{
					WeakThis->SetupMeshFromManifest();
				}
			});
		}
	}
}
#endif

// ============================================
// AInv_ItemWorldActorStatic
// ============================================

AInv_ItemWorldActorStatic::AInv_ItemWorldActorStatic()
{
	StaticMeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("StaticMeshComponent"));
	StaticMeshComponent->SetupAttachment(SceneRoot);
}

void AInv_ItemWorldActorStatic::SetupMeshFromManifest()
{
	if (!StaticMeshComponent)
	{
		return;
	}

	FInv_ItemManifest Manifest;
	if (!GetManifestForMeshSetup(Manifest))
	{
		// No valid manifest - clear the mesh
		UE_LOG(LogTemp, Warning, TEXT("ItemWorldActorStatic: No valid manifest found for %s"), *GetName());
		StaticMeshComponent->SetStaticMesh(nullptr);
		return;
	}

	const FInv_StaticMeshFragment* MeshFragment = Manifest.GetFragmentOfType<FInv_StaticMeshFragment>();
	if (!MeshFragment)
	{
		UE_LOG(LogTemp, Warning, TEXT("ItemWorldActorStatic: No StaticMeshFragment in manifest for %s (has %d fragments)"),
			*GetName(), Manifest.GetFragments().Num());
		StaticMeshComponent->SetStaticMesh(nullptr);
		return;
	}

	UStaticMesh* Mesh = MeshFragment->GetStaticMesh();
	if (Mesh)
	{
		UE_LOG(LogTemp, Log, TEXT("ItemWorldActorStatic: Setting mesh %s for %s"), *Mesh->GetName(), *GetName());
		StaticMeshComponent->SetStaticMesh(Mesh);
		StaticMeshComponent->SetRelativeTransform(MeshFragment->MeshOffset);
		StaticMeshComponent->SetRelativeScale3D(MeshFragment->MeshScale);
		// Note: Collision and physics settings should be configured in the Blueprint
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("ItemWorldActorStatic: StaticMeshFragment has null mesh for %s"), *GetName());
		StaticMeshComponent->SetStaticMesh(nullptr);
	}
}

UPrimitiveComponent* AInv_ItemWorldActorStatic::GetMeshComponent() const
{
	return StaticMeshComponent;
}

// ============================================
// AInv_ItemWorldActorSkeletal
// ============================================

AInv_ItemWorldActorSkeletal::AInv_ItemWorldActorSkeletal()
{
	SkeletalMeshComponent = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("SkeletalMeshComponent"));
	SkeletalMeshComponent->SetupAttachment(SceneRoot);
}

void AInv_ItemWorldActorSkeletal::SetupMeshFromManifest()
{
	if (!SkeletalMeshComponent)
	{
		return;
	}

	FInv_ItemManifest Manifest;
	if (!GetManifestForMeshSetup(Manifest))
	{
		// No valid manifest - clear the mesh
		UE_LOG(LogTemp, Warning, TEXT("ItemWorldActorSkeletal: No valid manifest found for %s"), *GetName());
		SkeletalMeshComponent->SetSkeletalMesh(nullptr);
		return;
	}

	const FInv_SkeletalMeshFragment* MeshFragment = Manifest.GetFragmentOfType<FInv_SkeletalMeshFragment>();
	if (!MeshFragment)
	{
		UE_LOG(LogTemp, Warning, TEXT("ItemWorldActorSkeletal: No SkeletalMeshFragment in manifest for %s (has %d fragments)"),
			*GetName(), Manifest.GetFragments().Num());
		SkeletalMeshComponent->SetSkeletalMesh(nullptr);
		return;
	}

	USkeletalMesh* Mesh = MeshFragment->GetSkeletalMesh();
	if (Mesh)
	{
		UE_LOG(LogTemp, Log, TEXT("ItemWorldActorSkeletal: Setting mesh %s for %s"), *Mesh->GetName(), *GetName());
		SkeletalMeshComponent->SetSkeletalMesh(Mesh);
		SkeletalMeshComponent->SetRelativeTransform(MeshFragment->MeshOffset);
		SkeletalMeshComponent->SetRelativeScale3D(MeshFragment->MeshScale);
		// Note: Collision and physics settings should be configured in the Blueprint

		// Set idle animation if specified
		UAnimationAsset* IdleAnim = MeshFragment->GetIdleAnimation();
		if (IdleAnim)
		{
			UE_LOG(LogTemp, Log, TEXT("ItemWorldActorSkeletal: Playing idle animation %s for %s"), *IdleAnim->GetName(), *GetName());
			SkeletalMeshComponent->PlayAnimation(IdleAnim, true);
		}
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("ItemWorldActorSkeletal: SkeletalMeshFragment has null mesh for %s"), *GetName());
		SkeletalMeshComponent->SetSkeletalMesh(nullptr);
	}
}

UPrimitiveComponent* AInv_ItemWorldActorSkeletal::GetMeshComponent() const
{
	return SkeletalMeshComponent;
}
