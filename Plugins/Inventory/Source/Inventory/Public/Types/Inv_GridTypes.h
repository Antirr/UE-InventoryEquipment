#pragma once

#include "GameplayTagContainer.h"
#include "Inv_GridTypes.generated.h"

class UInv_InventoryItem;

/**
 * Layout mode for inventory containers.
 * Determines how items are positioned in the grid.
 */
UENUM(BlueprintType)
enum class EInv_LayoutMode : uint8
{
	/** Use stored positions from InventoryItem.GridIndex */
	UseStoredPositions,

	/** Auto-flow items sequentially, ignoring stored positions. Uses SortMode for ordering. */
	AutoFlow
};

/**
 * Sort modes for inventory display.
 * Affects visual ordering only - does not mutate actual slot positions.
 */
UENUM(BlueprintType)
enum class EInv_SortMode : uint8
{
	Default,              // Category -> Rarity -> A-Z
	Alphabetical,         // A-Z
	ReverseAlphabetical,  // Z-A
	Rarity,               // Common -> Legendary (or reverse based on bSortAscending)
	Category,             // Group by category tag
	Recent                // Recently added first
};

USTRUCT(BlueprintType)
struct FInv_SlotAvailability
{
	GENERATED_BODY()

	FInv_SlotAvailability() {}
	FInv_SlotAvailability(int32 ItemIndex, int32 RoomToFill, bool bHasItem) : Index(ItemIndex), AmountToFill(RoomToFill), bItemAtIndex(bHasItem) {}

	UPROPERTY(BlueprintReadOnly, Category = "Inventory")
	int32 Index {INDEX_NONE};

	UPROPERTY(BlueprintReadOnly, Category = "Inventory")
	int32 AmountToFill {0};

	UPROPERTY(BlueprintReadOnly, Category = "Inventory")
	bool bItemAtIndex {false};
};

USTRUCT(BlueprintType)
struct FInv_SlotAvailabilityResult
{
	GENERATED_BODY()

	FInv_SlotAvailabilityResult() {}

	UPROPERTY(BlueprintReadOnly, Category = "Inventory")
	TObjectPtr<UInv_InventoryItem> Item;

	UPROPERTY(BlueprintReadOnly, Category = "Inventory")
	int32 TotalRoomToFill {0};

	UPROPERTY(BlueprintReadOnly, Category = "Inventory")
	int32 Remainder {0};

	UPROPERTY(BlueprintReadOnly, Category = "Inventory")
	bool bStackable {false};

	UPROPERTY(BlueprintReadOnly, Category = "Inventory")
	TArray<FInv_SlotAvailability> SlotAvailabilities;
};

UENUM(BlueprintType)
enum class EInv_TileQuadrant : uint8
{
	TopLeft,
	TopRight,
	BottomLeft,
	BottomRight,
	None
};

USTRUCT(BlueprintType)
struct FInv_TileParameters
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Inventory")
	FIntPoint TileCoordinates {};

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Inventory")
	int32 TileIndex {INDEX_NONE};

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Inventory")
	EInv_TileQuadrant TileQuadrant {EInv_TileQuadrant::None};
};

inline bool operator==(const FInv_TileParameters& A, const FInv_TileParameters& B)
{
	return A.TileCoordinates == B.TileCoordinates && A.TileIndex == B.TileIndex && A.TileQuadrant == B.TileQuadrant;
}

USTRUCT()
struct FInv_SpaceQuaryResult
{
	GENERATED_BODY()

public:
	// True if space quaried has no items in it
	bool bHasSpace {false};

	// Valid if there is a single item we can swap with
	TWeakObjectPtr<UInv_InventoryItem> ValidItem = nullptr;

	// Upper left index of the valid item, if there is one
	int32 UpperLeftIndex {INDEX_NONE};
};
