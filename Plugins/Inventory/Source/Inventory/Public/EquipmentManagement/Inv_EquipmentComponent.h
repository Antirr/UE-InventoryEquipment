// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "EquipmentManagement/Inv_EquipmentTypes.h"

#include "Inv_EquipmentComponent.generated.h"

class UInv_EquipmentHandler;
struct FGameplayTag;
struct FInv_ItemManifest;
struct FInv_EquipmentFragment;
struct FInv_MeshFragment;
class AInv_EquipActor;
class AInv_WeaponActorBase;
class AInv_WeaponActorStatic;
class AInv_WeaponActorSkeletal;
class APlayerController;
class UInv_InventoryItem;
class UInv_InventoryComponent;
class USkeletalMeshComponent;

/**
 * Delegate broadcast when an item is equipped to a specific slot.
 * @param SlotKey The slot where the item was equipped
 * @param Item The equipped item (nullptr if slot was cleared)
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnEquipmentSlotChanged, const FInv_EquipSlotKey&, SlotKey, UInv_InventoryItem*, Item);

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent), Blueprintable)
class INVENTORY_API UInv_EquipmentComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UInv_EquipmentComponent();

	void SetOwningSkeletalMesh(USkeletalMeshComponent* OwningMesh);
	void SetIsProxy(bool bProxy) { bIsProxy = bProxy; }
	void InitializeOwner(APlayerController* PlayerController);

	// ============================================
	// Slot Queries (SlotIndex defaults to 0)
	// ============================================

	/**
	 * Get the equipped item in a slot.
	 * @param Type Equipment type tag
	 * @param SlotIndex Slot index (default 0 for single-slot equipment)
	 * @return The equipped item, or nullptr if slot is empty
	 */
	UFUNCTION(BlueprintPure, Category = "Equipment|Query")
	UInv_InventoryItem* GetEquippedItem(const FGameplayTag& Type, uint8 SlotIndex = 0) const;

	/**
	 * Get the equipped item by slot key.
	 * @param SlotKey The compound slot key
	 * @return The equipped item, or nullptr if slot is empty
	 */
	UInv_InventoryItem* GetEquippedItem(const FInv_EquipSlotKey& SlotKey) const;

	/**
	 * Get the slot entry for a given slot.
	 * @param SlotKey The compound slot key
	 * @return Pointer to the slot entry, or nullptr if not found
	 */
	const FInv_EquippedSlotEntry* GetSlotEntry(const FInv_EquipSlotKey& SlotKey) const;

	/**
	 * Get the equipment fragment for an equipped item.
	 * @param Type Equipment type tag
	 * @param SlotIndex Slot index (default 0)
	 * @return The equipment fragment, or nullptr if slot is empty
	 */
	FInv_EquipmentFragment* GetEquipmentFragment(const FGameplayTag& Type, uint8 SlotIndex = 0) const;

	/**
	 * Check if a slot is occupied.
	 * @param Type Equipment type tag
	 * @param SlotIndex Slot index (default 0)
	 * @return True if the slot has an equipped item
	 */
	UFUNCTION(BlueprintPure, Category = "Equipment|Query")
	bool IsSlotOccupied(const FGameplayTag& Type, uint8 SlotIndex = 0) const;

	/**
	 * Get all equipped items of a given type (across all slot indices).
	 * @param Type Equipment type tag
	 * @return Array of equipped items
	 */
	UFUNCTION(BlueprintPure, Category = "Equipment|Query")
	TArray<UInv_InventoryItem*> GetAllEquippedItemsOfType(const FGameplayTag& Type) const;

	/**
	 * Get all occupied slot keys.
	 * @return Array of slot keys that have equipped items
	 */
	UFUNCTION(BlueprintPure, Category = "Equipment|Query")
	TArray<FInv_EquipSlotKey> GetOccupiedSlots() const;

	/**
	 * Find which slot an item is equipped in.
	 * @param Item The item to find
	 * @return The slot key, or invalid key if not equipped
	 */
	UFUNCTION(BlueprintPure, Category = "Equipment|Query")
	FInv_EquipSlotKey FindSlotForItem(UInv_InventoryItem* Item) const;

	// ============================================
	// Slot Management (for EquipSlotVM)
	// ============================================

	/**
	 * Equip an item to a specific slot.
	 * Called by EquipSlotVM when user equips an item.
	 * @param Item The item to equip
	 * @param SlotKey The target slot
	 * @return True if successfully equipped
	 */
	UFUNCTION(BlueprintCallable, Category = "Equipment|Actions")
	bool EquipItemToSlot(UInv_InventoryItem* Item, const FInv_EquipSlotKey& SlotKey);

	/**
	 * Unequip an item from a specific slot.
	 * Called by EquipSlotVM when user unequips an item.
	 * @param SlotKey The slot to unequip from
	 * @return The unequipped item, or nullptr if slot was empty
	 */
	UFUNCTION(BlueprintCallable, Category = "Equipment|Actions")
	UInv_InventoryItem* UnequipItemFromSlot(const FInv_EquipSlotKey& SlotKey);

	// ============================================
	// Server RPCs (Server-Authoritative Equipment)
	// ============================================

	/**
	 * Request the server to equip an item to a specific slot.
	 * Server validates the request and broadcasts result via delegates.
	 * @param Item The item to equip
	 * @param SlotKey The target slot
	 */
	UFUNCTION(Server, Reliable, Category = "Equipment|Actions")
	void Server_EquipItemToSlot(UInv_InventoryItem* Item, const FInv_EquipSlotKey& SlotKey);

	/**
	 * Request the server to unequip an item from a specific slot.
	 * Server validates the request and broadcasts result via delegates.
	 * @param SlotKey The slot to unequip from
	 */
	UFUNCTION(Server, Reliable, Category = "Equipment|Actions")
	void Server_UnequipItemFromSlot(const FInv_EquipSlotKey& SlotKey);

	// ============================================
	// Slot Change Events
	// ============================================

	/**
	 * Broadcast when an item is equipped to a specific slot.
	 * EquipSlotVMs listen to this to filter updates by their own SlotKey.
	 */
	UPROPERTY(BlueprintAssignable, Category = "Equipment|Events")
	FOnEquipmentSlotChanged OnEquipmentSlotEquipped;

	/**
	 * Broadcast when an item is unequipped from a specific slot.
	 * EquipSlotVMs listen to this to filter updates by their own SlotKey.
	 */
	UPROPERTY(BlueprintAssignable, Category = "Equipment|Events")
	FOnEquipmentSlotChanged OnEquipmentSlotUnequipped;

	// ============================================
	// Weapon Actor Pool Management
	// ============================================

	/**
	 * Acquire a static weapon actor from the pool.
	 * Gets an inactive actor if available, otherwise spawns a new one (up to max 2).
	 * @return The weapon actor, or nullptr if pool is full and all are active
	 */
	AInv_WeaponActorStatic* AcquireStaticWeaponActor();

	/**
	 * Acquire a skeletal weapon actor from the pool.
	 * Gets an inactive actor if available, otherwise spawns a new one (up to max 2).
	 * @return The weapon actor, or nullptr if pool is full and all are active
	 */
	AInv_WeaponActorSkeletal* AcquireSkeletalWeaponActor();

	/**
	 * Release a weapon actor back to the pool.
	 * Deactivates the actor and starts the idle destroy timer.
	 * @param Actor The weapon actor to release
	 */
	void ReleaseWeaponActor(AInv_WeaponActorBase* Actor);

	/**
	 * Equip a weapon to a slot.
	 * Determines mesh type from fragment and acquires actor from pool.
	 * The slot's equipment type tag determines which socket to use (e.g., RightHand -> right_hand_socket).
	 * @param SlotKey The target slot key (determines left/right hand from tag)
	 * @param MeshFragment The mesh fragment for visual configuration
	 * @param SocketName Socket to attach to
	 */
	void EquipWeaponToSlot(const FInv_EquipSlotKey& SlotKey, const FInv_MeshFragment* MeshFragment, FName SocketName);

	/**
	 * Unequip a weapon from a slot.
	 * Releases the actor back to the pool.
	 * @param SlotKey The slot key to unequip from
	 */
	void UnequipWeaponFromSlot(const FInv_EquipSlotKey& SlotKey);

	// ============================================
	// Armor Mesh Management
	// ============================================

	/**
	 * Apply an armor mesh to the character.
	 * @param ArmorSlot The armor slot type tag
	 * @param Mesh The skeletal mesh to apply
	 */
	void ApplyArmorMesh(const FGameplayTag& ArmorSlot, USkeletalMesh* Mesh);

	/**
	 * Clear an armor mesh from the character.
	 * @param ArmorSlot The armor slot type tag
	 */
	void ClearArmorMesh(const FGameplayTag& ArmorSlot);

	// ============================================
	// Equipment Handler (Strategy Pattern)
	// ============================================

	/**
	 * Get the equipment handler for this component.
	 * Handlers provide custom behavior for equip/unequip events (e.g., GAS integration).
	 * @return The equipment handler, or nullptr if none configured
	 */
	UFUNCTION(BlueprintPure, Category = "Equipment|Handler")
	UInv_EquipmentHandler* GetEquipmentHandler() const { return EquipmentHandler; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	// ============================================
	// Overridable Equipment Callbacks
	// ============================================

	/** Called when an item is equipped. Override in derived classes for custom behavior. */
	UFUNCTION()
	virtual void OnItemEquipped(UInv_InventoryItem* EquippedItem);

	/** Called when an item is unequipped. Override in derived classes for custom behavior. */
	UFUNCTION()
	virtual void OnItemUnequipped(UInv_InventoryItem* UnequippedItem);

	/**
	 * Called when an item is equipped to a specific slot.
	 * @param Item The equipped item
	 * @param SlotKey The slot the item was equipped to
	 */
	virtual void OnItemEquippedToSlot(UInv_InventoryItem* Item, const FInv_EquipSlotKey& SlotKey);

	/**
	 * Called when an item is unequipped from a specific slot.
	 * @param Item The unequipped item
	 * @param SlotKey The slot the item was unequipped from
	 */
	virtual void OnItemUnequippedFromSlot(UInv_InventoryItem* Item, const FInv_EquipSlotKey& SlotKey);

	/** Get the owning player controller */
	APlayerController* GetOwningPlayerController() const { return OwningPlayerController.Get(); }

	/** Get the owning skeletal mesh for actor attachment */
	USkeletalMeshComponent* GetOwningSkeletalMesh() const { return OwningSkeletalMesh.Get(); }

	/** Get the inventory component */
	UInv_InventoryComponent* GetInventoryComponent() const { return InventoryComponent.Get(); }

	// ============================================
	// Weapon Actor Pool Callbacks
	// ============================================

	/** Called when a weapon actor's idle timer expires */
	UFUNCTION()
	void OnWeaponActorIdleTimeout(AInv_WeaponActorBase* Actor);

private:
	// ============================================
	// Equipment Handler (Strategy Pattern)
	// ============================================

	/**
	 * Equipment handler for custom equip/unequip behavior.
	 * Select handler type in dropdown (e.g., GASEquipmentHandler for GAS integration).
	 * Handler receives callbacks for all equipment changes.
	 */
	UPROPERTY(EditAnywhere, Instanced, Category = "Equipment|Handler")
	TObjectPtr<UInv_EquipmentHandler> EquipmentHandler;

	// ============================================
	// Component References
	// ============================================

	TWeakObjectPtr<UInv_InventoryComponent> InventoryComponent;
	TWeakObjectPtr<APlayerController> OwningPlayerController;
	TWeakObjectPtr<USkeletalMeshComponent> OwningSkeletalMesh;

	void InitPlayerController();
	void InitInventoryComponent();
	AInv_EquipActor* SpawnEquippedActor(FInv_EquipmentFragment* EquipmentFragment, const FInv_ItemManifest& Manifest, USkeletalMeshComponent* MeshToAttachTo);

	// ============================================
	// Slot Storage
	// ============================================

	/** Slot -> Entry mapping for O(1) lookup */
	UPROPERTY()
	TMap<FInv_EquipSlotKey, FInv_EquippedSlotEntry> EquippedSlots;

	// ============================================
	// Weapon Actor Pools
	// ============================================

	/** Pool of static mesh weapon actors (max 2 for dual-wield) */
	UPROPERTY()
	TArray<TObjectPtr<AInv_WeaponActorStatic>> StaticWeaponActorPool;

	/** Pool of skeletal mesh weapon actors (max 2 for dual-wield) */
	UPROPERTY()
	TArray<TObjectPtr<AInv_WeaponActorSkeletal>> SkeletalWeaponActorPool;

	// Note: Weapon actors per slot are tracked via EquippedSlots[SlotKey].CachedEquipActor

	// ============================================
	// Legacy Support
	// ============================================

	UPROPERTY(VisibleAnywhere)
	TArray<TObjectPtr<AInv_EquipActor>> EquippedActors;

	AInv_EquipActor* FindEquippedActor(const FGameplayTag& EquipmentTypeTag);
	void RemoveEquippedActor(const FGameplayTag& EquipmentTypeTag);

	UFUNCTION()
	void OnPossessedPawnChange(APawn* OldPawn, APawn* NewPawn);

	bool bIsProxy {false};

	// ============================================
	// Internal Helpers
	// ============================================

	/** Spawn a weapon actor of the given class */
	template<typename TActorClass>
	TActorClass* SpawnWeaponActor();

	/** Clean up all weapon actors in pools */
	void CleanupWeaponActorPools();
};
