// Fill out your copyright notice in the Description page of Project Settings.

#include "Widgets/Inventory/HoverItem/Inv_HoverItem.h"

#include "Components/SizeBox.h"
#include "ViewModels/Inv_ItemVM.h"
#include "Items/Inv_InventoryItem.h"

void UInv_HoverItem::NativeOnInitialized()
{
	Super::NativeOnInitialized();
}

// ============================================
// ViewModel Binding
// ============================================

void UInv_HoverItem::SetItemViewModel(UInv_ItemVM* InViewModel)
{
	ItemViewModel = InViewModel;
	if (InViewModel)
	{
		UpdateSizeBox();
	}
}

void UInv_HoverItem::SetTileSize(float InTileSize)
{
	TileSize = InTileSize;
	UpdateSizeBox();
}

void UInv_HoverItem::SetSizeMultiplier(float InMultiplier)
{
	SizeMultiplier = FMath::Clamp(InMultiplier, 0.5f, 3.0f);
	UpdateSizeBox();
}

void UInv_HoverItem::UpdateSizeBox()
{
	if (!SizeBox_Root || !ItemViewModel)
	{
		return;
	}

	const FIntPoint GridSize = ItemViewModel->GridSize;
	const float GridPadding = ItemViewModel->GridPadding;

	// Calculate the actual widget size based on grid dimensions, tile size, and multiplier
	const float BaseWidth = GridSize.X * TileSize - GridPadding * 2.f;
	const float BaseHeight = GridSize.Y * TileSize - GridPadding * 2.f;
	const float Width = BaseWidth * SizeMultiplier;
	const float Height = BaseHeight * SizeMultiplier;

	SizeBox_Root->SetWidthOverride(Width);
	SizeBox_Root->SetHeightOverride(Height);
}

void UInv_HoverItem::Clear()
{
	ItemViewModel = nullptr;
	PreviousGridIndex = INDEX_NONE;
}

FGameplayTag UInv_HoverItem::GetItemType() const
{
	if (ItemViewModel)
	{
		return ItemViewModel->ItemType;
	}
	return FGameplayTag();
}

UInv_InventoryItem* UInv_HoverItem::GetInventoryItem() const
{
	if (ItemViewModel)
	{
		return ItemViewModel->GetInventoryItem();
	}
	return nullptr;
}

bool UInv_HoverItem::IsStackable() const
{
	if (ItemViewModel)
	{
		return ItemViewModel->bIsStackable;
	}
	return false;
}

int32 UInv_HoverItem::GetStackCount() const
{
	if (ItemViewModel)
	{
		return ItemViewModel->StackCount;
	}
	return 0;
}

FIntPoint UInv_HoverItem::GetGridDimensions() const
{
	if (ItemViewModel)
	{
		return ItemViewModel->GridSize;
	}
	return FIntPoint(1, 1);
}
