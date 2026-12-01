#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Types/Inv_GridTypes.h"
#include "Items/Inv_InventoryItem.h"
#include "Inv_InventorySlotData.generated.h"

/**
 * Data representing a single slot in the inventory grid.
 * This is the authoritative data layer - widgets read/write to this.
 */
USTRUCT(BlueprintType)
struct INVENTORY_API FInv_InventorySlotData
{
	GENERATED_BODY()

	FInv_InventorySlotData() = default;
	explicit FInv_InventorySlotData(int32 InSlotIndex)
		: SlotIndex(InSlotIndex)
	{
	}

	/** The index of this slot in the grid */
	UPROPERTY(BlueprintReadOnly, Category = "Slot")
	int32 SlotIndex = INDEX_NONE;

	/** If this slot is part of a multi-slot item, this is the upper-left slot index */
	UPROPERTY(BlueprintReadOnly, Category = "Slot")
	int32 UpperLeftIndex = INDEX_NONE;

	/** The item occupying this slot (if any) */
	UPROPERTY(BlueprintReadOnly, Category = "Slot")
	TWeakObjectPtr<UInv_InventoryItem> OccupyingItem;

	/** Current stack count (only valid on upper-left slot of stackable items) */
	UPROPERTY(BlueprintReadOnly, Category = "Slot")
	int32 StackCount = 0;

	/** Whether this slot is available for placement */
	bool IsAvailable() const { return !OccupyingItem.IsValid(); }

	/** Check if this is the upper-left slot of a multi-slot item */
	bool IsUpperLeftSlot() const { return UpperLeftIndex == SlotIndex; }

	/** Clear this slot */
	void Clear()
	{
		UpperLeftIndex = INDEX_NONE;
		OccupyingItem.Reset();
		StackCount = 0;
	}
};

/**
 * Represents a complete inventory grid's data for a single category.
 * Stored in InventoryComponent, used by widgets for display.
 */
USTRUCT(BlueprintType)
struct INVENTORY_API FInv_InventoryGridData
{
	GENERATED_BODY()

	FInv_InventoryGridData() = default;
	FInv_InventoryGridData(const FGameplayTag& InCategoryTag, int32 InRows, int32 InColumns)
		: CategoryTag(InCategoryTag)
		, Rows(InRows)
		, Columns(InColumns)
	{
		InitializeSlots();
	}

	/** Category tag this grid holds */
	UPROPERTY(BlueprintReadOnly, Category = "Grid")
	FGameplayTag CategoryTag;

	/** Grid dimensions */
	UPROPERTY(BlueprintReadOnly, Category = "Grid")
	int32 Rows = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Grid")
	int32 Columns = 0;

	/** All slot data */
	UPROPERTY(BlueprintReadOnly, Category = "Grid")
	TArray<FInv_InventorySlotData> Slots;

	/** Initialize slots based on rows/columns */
	void InitializeSlots()
	{
		const int32 TotalSlots = Rows * Columns;
		Slots.Empty(TotalSlots);
		for (int32 i = 0; i < TotalSlots; ++i)
		{
			Slots.Add(FInv_InventorySlotData(i));
		}
	}

	/** Get slot at index */
	FInv_InventorySlotData* GetSlot(int32 Index)
	{
		return Slots.IsValidIndex(Index) ? &Slots[Index] : nullptr;
	}

	const FInv_InventorySlotData* GetSlot(int32 Index) const
	{
		return Slots.IsValidIndex(Index) ? &Slots[Index] : nullptr;
	}

	/** Convert 2D coordinates to index */
	int32 GetIndexFromCoordinates(int32 X, int32 Y) const
	{
		if (X < 0 || X >= Columns || Y < 0 || Y >= Rows) return INDEX_NONE;
		return Y * Columns + X;
	}

	/** Convert index to 2D coordinates */
	FIntPoint GetCoordinatesFromIndex(int32 Index) const
	{
		if (!Slots.IsValidIndex(Index)) return FIntPoint(-1, -1);
		return FIntPoint(Index % Columns, Index / Columns);
	}

	/** Check if an item of given dimensions can fit at the specified index */
	bool CanFitItemAtIndex(int32 StartIndex, const FIntPoint& Dimensions) const
	{
		if (!Slots.IsValidIndex(StartIndex)) return false;

		const FIntPoint StartCoords = GetCoordinatesFromIndex(StartIndex);
		const int32 EndX = StartCoords.X + Dimensions.X;
		const int32 EndY = StartCoords.Y + Dimensions.Y;

		// Check bounds
		if (EndX > Columns || EndY > Rows) return false;

		// Check all slots are available
		for (int32 Y = StartCoords.Y; Y < EndY; ++Y)
		{
			for (int32 X = StartCoords.X; X < EndX; ++X)
			{
				const int32 SlotIndex = GetIndexFromCoordinates(X, Y);
				const FInv_InventorySlotData* Slot = GetSlot(SlotIndex);
				if (!Slot || !Slot->IsAvailable())
				{
					return false;
				}
			}
		}
		return true;
	}

	/** Place an item at the specified index, occupying all required slots */
	bool PlaceItemAtIndex(int32 StartIndex, UInv_InventoryItem* Item, const FIntPoint& Dimensions, int32 InitialStackCount = 1)
	{
		if (!CanFitItemAtIndex(StartIndex, Dimensions)) return false;

		const FIntPoint StartCoords = GetCoordinatesFromIndex(StartIndex);
		const int32 EndX = StartCoords.X + Dimensions.X;
		const int32 EndY = StartCoords.Y + Dimensions.Y;

		for (int32 Y = StartCoords.Y; Y < EndY; ++Y)
		{
			for (int32 X = StartCoords.X; X < EndX; ++X)
			{
				const int32 SlotIndex = GetIndexFromCoordinates(X, Y);
				if (FInv_InventorySlotData* Slot = GetSlot(SlotIndex))
				{
					Slot->OccupyingItem = TWeakObjectPtr<UInv_InventoryItem>(Item);
					Slot->UpperLeftIndex = StartIndex;
					Slot->StackCount = (SlotIndex == StartIndex) ? InitialStackCount : 0;
				}
			}
		}
		return true;
	}

	/** Remove an item from all slots it occupies */
	void RemoveItemFromSlots(int32 UpperLeftIndex, const FIntPoint& Dimensions)
	{
		const FIntPoint StartCoords = GetCoordinatesFromIndex(UpperLeftIndex);
		const int32 EndX = StartCoords.X + Dimensions.X;
		const int32 EndY = StartCoords.Y + Dimensions.Y;

		for (int32 Y = StartCoords.Y; Y < EndY; ++Y)
		{
			for (int32 X = StartCoords.X; X < EndX; ++X)
			{
				const int32 SlotIndex = GetIndexFromCoordinates(X, Y);
				if (FInv_InventorySlotData* Slot = GetSlot(SlotIndex))
				{
					Slot->Clear();
				}
			}
		}
	}

	/** Find first available index for an item of given dimensions */
	int32 FindFirstAvailableIndex(const FIntPoint& Dimensions) const
	{
		for (int32 i = 0; i < Slots.Num(); ++i)
		{
			if (CanFitItemAtIndex(i, Dimensions))
			{
				return i;
			}
		}
		return INDEX_NONE;
	}

	/** Update stack count for an item at given upper-left index */
	void SetStackCount(int32 UpperLeftIndex, int32 NewStackCount)
	{
		if (FInv_InventorySlotData* Slot = GetSlot(UpperLeftIndex))
		{
			Slot->StackCount = NewStackCount;
		}
	}

	/** Get stack count for an item at given upper-left index */
	int32 GetStackCount(int32 UpperLeftIndex) const
	{
		if (const FInv_InventorySlotData* Slot = GetSlot(UpperLeftIndex))
		{
			return Slot->StackCount;
		}
		return 0;
	}
};
