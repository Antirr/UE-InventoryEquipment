#include "EquipmentManagement/Handlers/Inv_EquipmentHandler.h"
#include "EquipmentManagement/Inv_EquipmentComponent.h"
#include "Items/Inv_InventoryItem.h"
#include "Items/Manifest/Inv_ItemManifest.h"
#include "Items/Fragments/Inv_ItemFragment.h"

UInv_EquipmentHandler::UInv_EquipmentHandler()
{
}

void UInv_EquipmentHandler::Initialize(UInv_EquipmentComponent* OwningComponent)
{
	OwnerComponent = OwningComponent;

	UE_LOG(LogTemp, Log, TEXT("EquipmentHandler::Initialize - Handler: %s, Owner: %s"),
		*GetClass()->GetName(),
		OwningComponent ? *OwningComponent->GetOwner()->GetName() : TEXT("nullptr"));
}

void UInv_EquipmentHandler::Deinitialize()
{
	UE_LOG(LogTemp, Log, TEXT("EquipmentHandler::Deinitialize - Handler: %s"),
		*GetClass()->GetName());

	OwnerComponent.Reset();
}

void UInv_EquipmentHandler::OnItemEquippedToSlot(UInv_InventoryItem* Item, const FInv_EquipSlotKey& SlotKey, const FInv_EquipmentFragment* Fragment)
{
	// Base implementation - does nothing
	// Derived handlers should override to apply effects
	UE_LOG(LogTemp, Log, TEXT("EquipmentHandler::OnItemEquippedToSlot - Item: %s, Slot: %s"),
		Item ? *Item->GetName() : TEXT("nullptr"),
		*SlotKey.EquipmentType.ToString());
}

void UInv_EquipmentHandler::OnItemUnequippedFromSlot(UInv_InventoryItem* Item, const FInv_EquipSlotKey& SlotKey, const FInv_EquipmentFragment* Fragment)
{
	// Base implementation - does nothing
	// Derived handlers should override to remove effects
	UE_LOG(LogTemp, Log, TEXT("EquipmentHandler::OnItemUnequippedFromSlot - Item: %s, Slot: %s"),
		Item ? *Item->GetName() : TEXT("nullptr"),
		*SlotKey.EquipmentType.ToString());
}

float UInv_EquipmentHandler::CalculateFinalAttributeValue(
	const FInv_ItemManifest& Manifest,
	const FInv_AttributeModifierFragment& BaseModifier,
	UAbilitySystemComponent* ASC) const
{
	// Base implementation - just return the base magnitude
	// GASEquipmentHandler will override with full pipeline
	return BaseModifier.Magnitude;
}

AActor* UInv_EquipmentHandler::GetOwningActor() const
{
	if (UInv_EquipmentComponent* Component = OwnerComponent.Get())
	{
		return Component->GetOwner();
	}
	return nullptr;
}
