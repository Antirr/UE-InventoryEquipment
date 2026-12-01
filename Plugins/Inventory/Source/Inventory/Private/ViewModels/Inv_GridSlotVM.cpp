#include "ViewModels/Inv_GridSlotVM.h"
#include "ViewModels/Inv_ItemContainerVM.h"
#include "ViewModels/Inv_ItemVM.h"

void UInv_GridSlotVM::InitializeSlot(int32 InSlotIndex, UInv_ItemContainerVM* InOwningContainer)
{
	SlotIndex = InSlotIndex;
	SlotState = EInv_GridSlotState::Unoccupied;
	bIsFocused = false;
	bIsHovered = false;
	OwningContainer = InOwningContainer;

	Initialize(nullptr);
}

void UInv_GridSlotVM::SetOwningContainer(UInv_ItemContainerVM* InContainer)
{
	OwningContainer = InContainer;
}

UInv_ItemContainerVM* UInv_GridSlotVM::GetOwningContainer() const
{
	return OwningContainer.Get();
}

// ============================================
// Occupancy Management
// ============================================

void UInv_GridSlotVM::SetOccupyingItem(UInv_ItemVM* InItem, int32 InOriginSlotIndex)
{
	OccupyingItem = TWeakObjectPtr<UInv_ItemVM>(InItem);
	OriginSlotIndex = InOriginSlotIndex;

	// Update visual state based on occupancy
	if (InItem)
	{
		SetSlotState(EInv_GridSlotState::Occupied);
	}
	else
	{
		SetSlotState(EInv_GridSlotState::Unoccupied);
	}
}

void UInv_GridSlotVM::ClearOccupancy()
{
	OccupyingItem.Reset();
	OriginSlotIndex = INDEX_NONE;
	SetSlotState(EInv_GridSlotState::Unoccupied);
}

UInv_ItemVM* UInv_GridSlotVM::GetOccupyingItem() const
{
	return OccupyingItem.Get();
}

// ============================================
// State Setters
// ============================================

void UInv_GridSlotVM::SetSlotState(EInv_GridSlotState NewState)
{
	if (SlotState != NewState)
	{
		SlotState = NewState;
		UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(SlotState);
		UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetCurrentBrush);
	}
}

void UInv_GridSlotVM::SetFocused(bool bNewFocused)
{
	if (bIsFocused != bNewFocused)
	{
		bIsFocused = bNewFocused;
		UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(bIsFocused);
	}
}

void UInv_GridSlotVM::SetHovered(bool bNewHovered)
{
	if (bIsHovered != bNewHovered)
	{
		bIsHovered = bNewHovered;
		UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(bIsHovered);
		// Note: Multi-slot highlighting is handled by SelectionVM, not here
	}
}

void UInv_GridSlotVM::SetHighlighted(bool bValid)
{
	// Use Selected for valid highlight, Invalid for invalid drop target
	EInv_GridSlotState NewState = bValid ? EInv_GridSlotState::Selected : EInv_GridSlotState::Invalid;

	// Only change if currently unoccupied or already in a highlight state
	if (SlotState == EInv_GridSlotState::Unoccupied ||
		SlotState == EInv_GridSlotState::Selected ||
		SlotState == EInv_GridSlotState::Invalid)
	{
		SetSlotState(NewState);
	}
}

void UInv_GridSlotVM::BroadcastVisualState()
{
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(SlotState);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetCurrentBrush);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(bIsFocused);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(bIsHovered);
}

// ============================================
// FieldNotify Getters
// ============================================

FSlateBrush UInv_GridSlotVM::GetCurrentBrush() const
{
	switch (SlotState)
	{
	case EInv_GridSlotState::Occupied:
		return Brush_Occupied;
	case EInv_GridSlotState::Selected:
		return Brush_Selected;
	case EInv_GridSlotState::Invalid:
		return Brush_Invalid;
	case EInv_GridSlotState::Unoccupied:
	default:
		return Brush_Unoccupied;
	}
}
