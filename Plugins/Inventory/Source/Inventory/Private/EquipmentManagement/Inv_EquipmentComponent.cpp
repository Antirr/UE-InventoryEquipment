// Fill out your copyright notice in the Description page of Project Settings.


#include "EquipmentManagement/Inv_EquipmentComponent.h"

#include "EquipmentManagement/Handlers/Inv_EquipmentHandler.h"
#include "InventoryManagement/Components/Inv_InventoryComponent.h"
#include "InventoryManagement/Utils/Inv_InventoryStatics.h"
#include "EquipmentManagement/EquipActor/Inv_EquipActor.h"
#include "EquipmentManagement/EquipActor/Inv_WeaponActorBase.h"
#include "EquipmentManagement/EquipActor/Inv_WeaponActorStatic.h"
#include "EquipmentManagement/EquipActor/Inv_WeaponActorSkeletal.h"
#include "Items/Fragments/Inv_ItemFragment.h"
#include "Items/Manifest/Inv_ItemManifest.h"
#include "Items/Inv_InventoryItem.h"
#include "Settings/Inv_DeveloperSettings.h"
#include "GameFramework/Character.h"

UInv_EquipmentComponent::UInv_EquipmentComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UInv_EquipmentComponent::BeginPlay()
{
	Super::BeginPlay();

	// Initialize the equipment handler if configured
	if (EquipmentHandler)
	{
		EquipmentHandler->Initialize(this);
	}

	InitPlayerController();
}

void UInv_EquipmentComponent::InitPlayerController()
{
	if (OwningPlayerController = Cast<APlayerController>(GetOwner()); OwningPlayerController.IsValid())
	{
		if (ACharacter* OwningCharacter = Cast<ACharacter>(OwningPlayerController->GetPawn()); IsValid(OwningCharacter))
		{
			OnPossessedPawnChange(nullptr, OwningCharacter);
		}
		else
		{
			OwningPlayerController->OnPossessedPawnChanged.AddDynamic(this, &ThisClass::OnPossessedPawnChange);
		}
	}
}

void UInv_EquipmentComponent::OnPossessedPawnChange(APawn* OldPawn, APawn* NewPawn)
{
	if (ACharacter* OwningCharacter = Cast<ACharacter>(NewPawn); IsValid(OwningCharacter))
	{
		OwningSkeletalMesh = OwningCharacter->GetMesh();
	}
	InitInventoryComponent();
}

void UInv_EquipmentComponent::InitInventoryComponent()
{
	UE_LOG(LogTemp, Log, TEXT("EquipmentComponent: Initializing with InventoryComponent"));
	InventoryComponent = UInv_InventoryStatics::GetInventoryComponent(OwningPlayerController.Get());
	if (!InventoryComponent.IsValid())
	{
		UE_LOG(LogTemp, Warning, TEXT("EquipmentComponent: Failed to find InventoryComponent"));
		return;
	}

	UE_LOG(LogTemp, Log, TEXT("EquipmentComponent: Successfully linked to InventoryComponent"));
	// NOTE: Legacy delegate bindings removed. Equipment flow now uses:
	// - EquipItemToSlot() -> OnItemEquippedToSlot() -> Handler notification
	// - UnequipItemFromSlot() -> OnItemUnequippedFromSlot() -> Handler notification
}

void UInv_EquipmentComponent::SetOwningSkeletalMesh(USkeletalMeshComponent* OwningMesh)
{
	OwningSkeletalMesh = OwningMesh;
}

void UInv_EquipmentComponent::InitializeOwner(APlayerController* PlayerController)
{
	if (IsValid(PlayerController))
	{
		OwningPlayerController = PlayerController;
	}
	InitInventoryComponent();
}

void UInv_EquipmentComponent::OnItemEquipped(UInv_InventoryItem* EquippedItem)
{
	if (!IsValid(EquippedItem)) return;
	if (!OwningPlayerController->HasAuthority()) return;
	
	FInv_ItemManifest& ItemManifest = EquippedItem->GetItemManifestMutable();
	FInv_EquipmentFragment* EquipmentFragment = ItemManifest.GetFragmentOfTypeMutable<FInv_EquipmentFragment>();
	if (!EquipmentFragment) return;

	if (!bIsProxy)
	{
		EquipmentFragment->OnEquip(OwningPlayerController.Get());
	}

	if (!OwningSkeletalMesh.IsValid()) return;
	AInv_EquipActor* SpawnedEquipActor = SpawnEquippedActor(EquipmentFragment, ItemManifest, OwningSkeletalMesh.Get());
	if (SpawnedEquipActor)
	{
		EquippedActors.Add(SpawnedEquipActor);
	}
}

AInv_EquipActor* UInv_EquipmentComponent::SpawnEquippedActor(FInv_EquipmentFragment* EquipmentFragment, const FInv_ItemManifest& Manifest, USkeletalMeshComponent* MeshToAttachTo)
{
	const FGameplayTag ItemType = Manifest.GetItemType();
	UE_LOG(LogTemp, Warning, TEXT("Spawning Equipped Actor: %s"), *ItemType.ToString());
	AInv_EquipActor* SpawnedEquipActor = EquipmentFragment->SpawnAttachedActor(MeshToAttachTo);
	if (!SpawnedEquipActor)
	{
		UE_LOG(LogTemp, Warning, TEXT("Failed to spawn equipped actor for %s"), *ItemType.ToString());
		return nullptr;
	}

	SpawnedEquipActor->SetEquipmentType(ItemType);
	SpawnedEquipActor->SetOwner(GetOwner());

	// Initialize mesh from manifest (for data-driven mesh configuration)
	SpawnedEquipActor->InitializeFromManifest(Manifest);

	EquipmentFragment->SetEquippedActor(SpawnedEquipActor);
	return SpawnedEquipActor;
}

void UInv_EquipmentComponent::OnItemUnequipped(UInv_InventoryItem* UnequippedItem)
{
	if (!IsValid(UnequippedItem)) return;
	if (!OwningPlayerController->HasAuthority()) return;
	
	FInv_ItemManifest& ItemManifest = UnequippedItem->GetItemManifestMutable();
	FInv_EquipmentFragment* EquipmentFragment = ItemManifest.GetFragmentOfTypeMutable<FInv_EquipmentFragment>();
	if (!EquipmentFragment) return;

	if (!bIsProxy)
	{
		EquipmentFragment->OnUnequip(OwningPlayerController.Get());
	}

	RemoveEquippedActor(ItemManifest.GetItemType());
}

void UInv_EquipmentComponent::RemoveEquippedActor(const FGameplayTag& EquipmentTypeTag)
{
	if (AInv_EquipActor* EquippedActor = FindEquippedActor(EquipmentTypeTag); IsValid(EquippedActor))
	{
		EquippedActors.Remove(EquippedActor);
		EquippedActor->Destroy();
	}
}

AInv_EquipActor* UInv_EquipmentComponent::FindEquippedActor(const FGameplayTag& EquipmentTypeTag)
{
	auto FoundActor = EquippedActors.FindByPredicate([&EquipmentTypeTag](const AInv_EquipActor* EquippedActor)
	{
		return EquippedActor->GetEquipmentType().MatchesTagExact(EquipmentTypeTag);
	});
	return FoundActor ? *FoundActor : nullptr;
}

void UInv_EquipmentComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// Deinitialize the equipment handler
	if (EquipmentHandler)
	{
		EquipmentHandler->Deinitialize();
	}

	CleanupWeaponActorPools();
	Super::EndPlay(EndPlayReason);
}

// ============================================
// Slot Queries
// ============================================

UInv_InventoryItem* UInv_EquipmentComponent::GetEquippedItem(const FGameplayTag& Type, uint8 SlotIndex) const
{
	return GetEquippedItem(FInv_EquipSlotKey::Make(Type, SlotIndex));
}

UInv_InventoryItem* UInv_EquipmentComponent::GetEquippedItem(const FInv_EquipSlotKey& SlotKey) const
{
	if (const FInv_EquippedSlotEntry* Entry = GetSlotEntry(SlotKey))
	{
		return Entry->GetItem();
	}
	return nullptr;
}

const FInv_EquippedSlotEntry* UInv_EquipmentComponent::GetSlotEntry(const FInv_EquipSlotKey& SlotKey) const
{
	return EquippedSlots.Find(SlotKey);
}

FInv_EquipmentFragment* UInv_EquipmentComponent::GetEquipmentFragment(const FGameplayTag& Type, uint8 SlotIndex) const
{
	if (const FInv_EquippedSlotEntry* Entry = GetSlotEntry(FInv_EquipSlotKey::Make(Type, SlotIndex)))
	{
		return Entry->GetFragment();
	}
	return nullptr;
}

bool UInv_EquipmentComponent::IsSlotOccupied(const FGameplayTag& Type, uint8 SlotIndex) const
{
	if (const FInv_EquippedSlotEntry* Entry = GetSlotEntry(FInv_EquipSlotKey::Make(Type, SlotIndex)))
	{
		return Entry->IsValid();
	}
	return false;
}

TArray<UInv_InventoryItem*> UInv_EquipmentComponent::GetAllEquippedItemsOfType(const FGameplayTag& Type) const
{
	TArray<UInv_InventoryItem*> Result;
	for (const auto& Pair : EquippedSlots)
	{
		if (Pair.Key.EquipmentType.MatchesTagExact(Type))
		{
			if (UInv_InventoryItem* Item = Pair.Value.GetItem())
			{
				Result.Add(Item);
			}
		}
	}
	return Result;
}

TArray<FInv_EquipSlotKey> UInv_EquipmentComponent::GetOccupiedSlots() const
{
	TArray<FInv_EquipSlotKey> Result;
	for (const auto& Pair : EquippedSlots)
	{
		if (Pair.Value.IsValid())
		{
			Result.Add(Pair.Key);
		}
	}
	return Result;
}

FInv_EquipSlotKey UInv_EquipmentComponent::FindSlotForItem(UInv_InventoryItem* Item) const
{
	if (!IsValid(Item))
	{
		return FInv_EquipSlotKey();
	}

	for (const auto& Pair : EquippedSlots)
	{
		if (Pair.Value.GetItem() == Item)
		{
			return Pair.Key;
		}
	}

	return FInv_EquipSlotKey();
}

bool UInv_EquipmentComponent::EquipItemToSlot(UInv_InventoryItem* Item, const FInv_EquipSlotKey& SlotKey)
{
	if (!IsValid(Item) || !SlotKey.IsValid())
	{
		UE_LOG(LogTemp, Warning, TEXT("EquipItemToSlot: Invalid parameters - Item: %p, SlotKey: %s"),
			Item, *SlotKey.ToString());
		return false;
	}

	// Check if slot is already occupied
	FInv_EquippedSlotEntry& Entry = EquippedSlots.FindOrAdd(SlotKey);
	if (Entry.IsValid())
	{
		UE_LOG(LogTemp, Warning, TEXT("EquipItemToSlot: Slot %s already occupied by %s"),
			*SlotKey.ToString(), *Entry.GetItem()->GetName());
		return false;
	}

	// Store the item reference
	Entry.EquippedItem = Item;

	UE_LOG(LogTemp, Log, TEXT("EquipItemToSlot: Equipped %s to slot %s"),
		*Item->GetName(), *SlotKey.ToString());

	// Notify callbacks
	OnItemEquippedToSlot(Item, SlotKey);

	return true;
}

UInv_InventoryItem* UInv_EquipmentComponent::UnequipItemFromSlot(const FInv_EquipSlotKey& SlotKey)
{
	if (!SlotKey.IsValid())
	{
		return nullptr;
	}

	FInv_EquippedSlotEntry* Entry = EquippedSlots.Find(SlotKey);
	if (!Entry || !Entry->IsValid())
	{
		UE_LOG(LogTemp, Log, TEXT("UnequipItemFromSlot: Slot %s is already empty"), *SlotKey.ToString());
		return nullptr;
	}

	UInv_InventoryItem* UnequippedItem = Entry->GetItem();

	UE_LOG(LogTemp, Log, TEXT("UnequipItemFromSlot: Unequipping %s from slot %s"),
		*UnequippedItem->GetName(), *SlotKey.ToString());

	// Clear the slot
	Entry->EquippedItem.Reset();

	// Notify callbacks
	OnItemUnequippedFromSlot(UnequippedItem, SlotKey);

	return UnequippedItem;
}

// ============================================
// Server RPCs (Server-Authoritative Equipment)
// ============================================

void UInv_EquipmentComponent::Server_EquipItemToSlot_Implementation(UInv_InventoryItem* Item, const FInv_EquipSlotKey& SlotKey)
{
	UE_LOG(LogTemp, Log, TEXT("Server_EquipItemToSlot: Received request - Item: %s, Slot: %s"),
		Item ? *Item->GetName() : TEXT("nullptr"),
		*SlotKey.ToString());

	if (!IsValid(Item) || !SlotKey.IsValid())
	{
		UE_LOG(LogTemp, Warning, TEXT("Server_EquipItemToSlot: Invalid parameters"));
		return;
	}

	// Server-side validation: Check if the item has an equipment fragment
	const FInv_ItemManifest& Manifest = Item->GetItemManifest();
	const FInv_EquipmentFragment* EquipFragment = Manifest.GetFragmentOfType<FInv_EquipmentFragment>();
	if (!EquipFragment)
	{
		UE_LOG(LogTemp, Warning, TEXT("Server_EquipItemToSlot: Item %s has no EquipmentFragment"),
			*Item->GetName());
		return;
	}

	// Check if slot is occupied - if so, unequip first
	if (FInv_EquippedSlotEntry* ExistingEntry = EquippedSlots.Find(SlotKey))
	{
		if (ExistingEntry->IsValid())
		{
			UE_LOG(LogTemp, Log, TEXT("Server_EquipItemToSlot: Slot %s occupied, unequipping current item first"),
				*SlotKey.ToString());
			UnequipItemFromSlot(SlotKey);
		}
	}

	// Equip the item (this broadcasts OnEquipmentSlotEquipped)
	if (EquipItemToSlot(Item, SlotKey))
	{
		UE_LOG(LogTemp, Log, TEXT("Server_EquipItemToSlot: Successfully equipped %s to slot %s"),
			*Item->GetName(), *SlotKey.ToString());
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("Server_EquipItemToSlot: Failed to equip %s to slot %s"),
			*Item->GetName(), *SlotKey.ToString());
	}
}

void UInv_EquipmentComponent::Server_UnequipItemFromSlot_Implementation(const FInv_EquipSlotKey& SlotKey)
{
	UE_LOG(LogTemp, Log, TEXT("Server_UnequipItemFromSlot: Received request - Slot: %s"),
		*SlotKey.ToString());

	if (!SlotKey.IsValid())
	{
		UE_LOG(LogTemp, Warning, TEXT("Server_UnequipItemFromSlot: Invalid slot key"));
		return;
	}

	// Unequip the item (this broadcasts OnEquipmentSlotUnequipped)
	UInv_InventoryItem* UnequippedItem = UnequipItemFromSlot(SlotKey);
	if (UnequippedItem)
	{
		UE_LOG(LogTemp, Log, TEXT("Server_UnequipItemFromSlot: Successfully unequipped %s from slot %s"),
			*UnequippedItem->GetName(), *SlotKey.ToString());
	}
	else
	{
		UE_LOG(LogTemp, Log, TEXT("Server_UnequipItemFromSlot: Slot %s was already empty"),
			*SlotKey.ToString());
	}
}

// ============================================
// Weapon Actor Pool Management
// ============================================

AInv_WeaponActorStatic* UInv_EquipmentComponent::AcquireStaticWeaponActor()
{
	// First, try to find an inactive actor in the pool
	for (AInv_WeaponActorStatic* Actor : StaticWeaponActorPool)
	{
		if (IsValid(Actor) && !Actor->IsActive())
		{
			Actor->CancelIdleDestroyTimer();
			Actor->Activate();
			return Actor;
		}
	}

	// Pool full (max 2) and all active
	if (StaticWeaponActorPool.Num() >= 2)
	{
		return nullptr;
	}

	// Spawn a new actor
	AInv_WeaponActorStatic* NewActor = SpawnWeaponActor<AInv_WeaponActorStatic>();
	if (NewActor)
	{
		StaticWeaponActorPool.Add(NewActor);
		NewActor->Activate();

		// Bind the idle timeout callback
		NewActor->OnIdleTimeout.AddDynamic(this, &ThisClass::OnWeaponActorIdleTimeout);
	}
	return NewActor;
}

AInv_WeaponActorSkeletal* UInv_EquipmentComponent::AcquireSkeletalWeaponActor()
{
	// First, try to find an inactive actor in the pool
	for (AInv_WeaponActorSkeletal* Actor : SkeletalWeaponActorPool)
	{
		if (IsValid(Actor) && !Actor->IsActive())
		{
			Actor->CancelIdleDestroyTimer();
			Actor->Activate();
			return Actor;
		}
	}

	// Pool full (max 2) and all active
	if (SkeletalWeaponActorPool.Num() >= 2)
	{
		return nullptr;
	}

	// Spawn a new actor
	AInv_WeaponActorSkeletal* NewActor = SpawnWeaponActor<AInv_WeaponActorSkeletal>();
	if (NewActor)
	{
		SkeletalWeaponActorPool.Add(NewActor);
		NewActor->Activate();

		// Bind the idle timeout callback
		NewActor->OnIdleTimeout.AddDynamic(this, &ThisClass::OnWeaponActorIdleTimeout);
	}
	return NewActor;
}

void UInv_EquipmentComponent::ReleaseWeaponActor(AInv_WeaponActorBase* Actor)
{
	if (!IsValid(Actor))
	{
		return;
	}

	Actor->Deactivate();

	// Start idle destroy timer from settings
	float DestroyDelay = 300.f; // Default 5 minutes
	if (const UInv_DeveloperSettings* Settings = UInv_DeveloperSettings::Get())
	{
		DestroyDelay = Settings->WeaponActorIdleDestroyDelay;
	}

	Actor->StartIdleDestroyTimer(DestroyDelay);
}

void UInv_EquipmentComponent::OnWeaponActorIdleTimeout(AInv_WeaponActorBase* Actor)
{
	if (!IsValid(Actor))
	{
		return;
	}

	// Remove from pool and destroy
	if (AInv_WeaponActorStatic* StaticActor = Cast<AInv_WeaponActorStatic>(Actor))
	{
		StaticWeaponActorPool.Remove(StaticActor);
	}
	else if (AInv_WeaponActorSkeletal* SkeletalActor = Cast<AInv_WeaponActorSkeletal>(Actor))
	{
		SkeletalWeaponActorPool.Remove(SkeletalActor);
	}

	Actor->Destroy();
}

void UInv_EquipmentComponent::EquipWeaponToSlot(const FInv_EquipSlotKey& SlotKey, const FInv_MeshFragment* MeshFragment, FName SocketName)
{
	if (!SlotKey.IsValid() || !MeshFragment || !OwningSkeletalMesh.IsValid())
	{
		UE_LOG(LogTemp, Warning, TEXT("EquipWeaponToSlot: Invalid parameters - SlotKey: %s, MeshFragment: %p, OwningMesh: %p"),
			*SlotKey.ToString(), MeshFragment, OwningSkeletalMesh.Get());
		return;
	}

	AInv_WeaponActorBase* WeaponActor = nullptr;

	// Acquire appropriate actor type based on mesh fragment
	if (MeshFragment->UsesStaticMesh())
	{
		WeaponActor = AcquireStaticWeaponActor();
		UE_LOG(LogTemp, Log, TEXT("EquipWeaponToSlot: Acquired static weapon actor for slot %s"), *SlotKey.ToString());
	}
	else if (MeshFragment->UsesSkeletalMesh())
	{
		WeaponActor = AcquireSkeletalWeaponActor();
		UE_LOG(LogTemp, Log, TEXT("EquipWeaponToSlot: Acquired skeletal weapon actor for slot %s"), *SlotKey.ToString());
	}

	if (!WeaponActor)
	{
		UE_LOG(LogTemp, Warning, TEXT("EquipWeaponToSlot: Failed to acquire weapon actor for slot %s"), *SlotKey.ToString());
		return;
	}

	// Set mesh and attach
	WeaponActor->SetMesh(MeshFragment);
	WeaponActor->AttachToSocket(OwningSkeletalMesh.Get(), SocketName);

	// Update the slot entry with the weapon actor reference
	FInv_EquippedSlotEntry& Entry = EquippedSlots.FindOrAdd(SlotKey);
	Entry.CachedEquipActor = WeaponActor;

	UE_LOG(LogTemp, Log, TEXT("EquipWeaponToSlot: Weapon equipped to slot %s, attached to socket %s"),
		*SlotKey.ToString(), *SocketName.ToString());
}

void UInv_EquipmentComponent::UnequipWeaponFromSlot(const FInv_EquipSlotKey& SlotKey)
{
	if (!SlotKey.IsValid())
	{
		return;
	}

	FInv_EquippedSlotEntry* Entry = EquippedSlots.Find(SlotKey);
	if (!Entry || !Entry->HasActor())
	{
		UE_LOG(LogTemp, Log, TEXT("UnequipWeaponFromSlot: No weapon actor in slot %s"), *SlotKey.ToString());
		return;
	}

	if (AInv_WeaponActorBase* Weapon = Entry->GetActor())
	{
		UE_LOG(LogTemp, Log, TEXT("UnequipWeaponFromSlot: Releasing weapon actor from slot %s"), *SlotKey.ToString());
		Weapon->ClearMesh();
		Weapon->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
		ReleaseWeaponActor(Weapon);
	}

	Entry->CachedEquipActor.Reset();
}

// ============================================
// Armor Mesh Management
// ============================================

void UInv_EquipmentComponent::ApplyArmorMesh(const FGameplayTag& ArmorSlot, USkeletalMesh* Mesh)
{
	// TODO: Implement mesh merge on character skeletal mesh
	// This would involve getting the character's skeletal mesh component
	// and setting the appropriate mesh slot based on the ArmorSlot tag
	UE_LOG(LogTemp, Warning, TEXT("ApplyArmorMesh not yet implemented for slot: %s"), *ArmorSlot.ToString());
}

void UInv_EquipmentComponent::ClearArmorMesh(const FGameplayTag& ArmorSlot)
{
	// TODO: Implement clearing mesh from character skeletal mesh
	UE_LOG(LogTemp, Warning, TEXT("ClearArmorMesh not yet implemented for slot: %s"), *ArmorSlot.ToString());
}

// ============================================
// Slot Callbacks
// ============================================

void UInv_EquipmentComponent::OnItemEquippedToSlot(UInv_InventoryItem* Item, const FInv_EquipSlotKey& SlotKey)
{
	UE_LOG(LogTemp, Log, TEXT("OnItemEquippedToSlot: Slot %s, Item: %s"),
		*SlotKey.ToString(), Item ? *Item->GetName() : TEXT("nullptr"));

	if (Item)
	{
		const FInv_ItemManifest& Manifest = Item->GetItemManifest();
		const FInv_EquipmentFragment* EquipFragment = Manifest.GetFragmentOfType<FInv_EquipmentFragment>();

		// Handle visual mesh spawning based on equipment type
		if (EquipFragment && EquipFragment->UsesSpawnedActor())
		{
			// Get mesh fragment for visual configuration
			const FInv_MeshFragment* MeshFragment = Manifest.GetFragmentOfType<FInv_MeshFragment>();
			if (MeshFragment)
			{
				FName SocketName = EquipFragment->GetSocketAttachPoint();
				UE_LOG(LogTemp, Log, TEXT("OnItemEquippedToSlot: Spawning weapon actor for slot %s, socket: %s"),
					*SlotKey.ToString(), *SocketName.ToString());
				EquipWeaponToSlot(SlotKey, MeshFragment, SocketName);
			}
			else
			{
				UE_LOG(LogTemp, Warning, TEXT("OnItemEquippedToSlot: Item %s uses spawned actor but has no MeshFragment"),
					*Item->GetName());
			}
		}

		// Notify the equipment handler (for GAS effects, etc.)
		if (EquipmentHandler)
		{
			EquipmentHandler->OnItemEquippedToSlot(Item, SlotKey, EquipFragment);
		}
	}

	// Broadcast to all listeners (EquipSlotVMs filter by their own SlotKey)
	OnEquipmentSlotEquipped.Broadcast(SlotKey, Item);
}

void UInv_EquipmentComponent::OnItemUnequippedFromSlot(UInv_InventoryItem* Item, const FInv_EquipSlotKey& SlotKey)
{
	UE_LOG(LogTemp, Log, TEXT("OnItemUnequippedFromSlot: Slot %s, Item: %s"),
		*SlotKey.ToString(), Item ? *Item->GetName() : TEXT("nullptr"));

	// Handle visual mesh removal - do this first before clearing references
	UnequipWeaponFromSlot(SlotKey);

	// Notify the equipment handler (for GAS effects cleanup, etc.)
	if (EquipmentHandler && Item)
	{
		const FInv_EquipmentFragment* Fragment = Item->GetItemManifest().GetFragmentOfType<FInv_EquipmentFragment>();
		EquipmentHandler->OnItemUnequippedFromSlot(Item, SlotKey, Fragment);
	}

	// Broadcast to all listeners (EquipSlotVMs filter by their own SlotKey)
	OnEquipmentSlotUnequipped.Broadcast(SlotKey, Item);
}

// ============================================
// Internal Helpers
// ============================================

template<typename TActorClass>
TActorClass* UInv_EquipmentComponent::SpawnWeaponActor()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	// Get class from settings
	TSubclassOf<TActorClass> ActorClass = nullptr;
	if (const UInv_DeveloperSettings* Settings = UInv_DeveloperSettings::Get())
	{
		if constexpr (std::is_same_v<TActorClass, AInv_WeaponActorStatic>)
		{
			ActorClass = Settings->StaticWeaponActorClass;
		}
		else if constexpr (std::is_same_v<TActorClass, AInv_WeaponActorSkeletal>)
		{
			ActorClass = Settings->SkeletalWeaponActorClass;
		}
	}

	// Fall back to default class
	if (!ActorClass)
	{
		ActorClass = TActorClass::StaticClass();
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = GetOwner();
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	return World->SpawnActor<TActorClass>(ActorClass, FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams);
}

void UInv_EquipmentComponent::CleanupWeaponActorPools()
{
	UE_LOG(LogTemp, Log, TEXT("CleanupWeaponActorPools: Cleaning up %d static and %d skeletal weapon actors"),
		StaticWeaponActorPool.Num(), SkeletalWeaponActorPool.Num());

	for (AInv_WeaponActorStatic* Actor : StaticWeaponActorPool)
	{
		if (IsValid(Actor))
		{
			Actor->Destroy();
		}
	}
	StaticWeaponActorPool.Empty();

	for (AInv_WeaponActorSkeletal* Actor : SkeletalWeaponActorPool)
	{
		if (IsValid(Actor))
		{
			Actor->Destroy();
		}
	}
	SkeletalWeaponActorPool.Empty();

	// Clear cached weapon actor references from all slot entries
	for (auto& Pair : EquippedSlots)
	{
		Pair.Value.CachedEquipActor.Reset();
	}
}

// Explicit template instantiations
template AInv_WeaponActorStatic* UInv_EquipmentComponent::SpawnWeaponActor<AInv_WeaponActorStatic>();
template AInv_WeaponActorSkeletal* UInv_EquipmentComponent::SpawnWeaponActor<AInv_WeaponActorSkeletal>();