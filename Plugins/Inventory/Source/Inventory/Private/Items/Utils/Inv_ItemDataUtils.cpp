#include "Items/Utils/Inv_ItemDataUtils.h"
#include "Items/Data/Inv_ItemData.h"
#include "Items/Manifest/Inv_ItemManifest.h"
#include "Settings/Inv_DeveloperSettings.h"
#include "Engine/DataTable.h"

bool UInv_ItemDataUtils::ResolveItemData(const FDataTableRowHandle& Handle, FInv_ItemData& OutItemData)
{
	if (!Handle.DataTable || Handle.RowName.IsNone())
	{
		return false;
	}

	const FInv_ItemData* FoundRow = Handle.DataTable->FindRow<FInv_ItemData>(Handle.RowName, TEXT("ResolveItemData"));
	if (!FoundRow)
	{
		return false;
	}

	OutItemData = *FoundRow;
	return true;
}

bool UInv_ItemDataUtils::GetMergedManifestFromHandle(const FDataTableRowHandle& Handle, FInv_ItemManifest& OutManifest)
{
	FInv_ItemData ItemData;
	if (!ResolveItemData(Handle, ItemData))
	{
		UE_LOG(LogTemp, Warning, TEXT("GetMergedManifestFromHandle: Failed to resolve ItemData from handle (DataTable: %s, Row: %s)"),
			Handle.DataTable ? *Handle.DataTable->GetName() : TEXT("null"),
			*Handle.RowName.ToString());
		return false;
	}

	OutManifest = UInv_DeveloperSettings::BuildMergedManifest(ItemData);
	UE_LOG(LogTemp, Log, TEXT("GetMergedManifestFromHandle: Built manifest with %d fragments from row %s"),
		OutManifest.GetFragments().Num(), *Handle.RowName.ToString());
	return true;
}

bool UInv_ItemDataUtils::FindItemDataByType(const FGameplayTag& ItemType, FInv_ItemData& OutItemData)
{
	UDataTable* DataTable = GetItemDataTable();
	if (!DataTable)
	{
		return false;
	}

	// Iterate through all rows to find matching ItemType
	TArray<FName> RowNames = DataTable->GetRowNames();
	for (const FName& RowName : RowNames)
	{
		const FInv_ItemData* Row = DataTable->FindRow<FInv_ItemData>(RowName, TEXT("FindItemDataByType"));
		if (Row && Row->ItemType == ItemType)
		{
			OutItemData = *Row;
			return true;
		}
	}

	return false;
}

bool UInv_ItemDataUtils::IsValidItemDataHandle(const FDataTableRowHandle& Handle)
{
	if (!Handle.DataTable || Handle.RowName.IsNone())
	{
		return false;
	}

	return Handle.DataTable->FindRow<FInv_ItemData>(Handle.RowName, TEXT("IsValidItemDataHandle")) != nullptr;
}

UDataTable* UInv_ItemDataUtils::GetItemDataTable()
{
	const UInv_DeveloperSettings* Settings = UInv_DeveloperSettings::Get();
	if (!Settings)
	{
		return nullptr;
	}

	return Settings->ItemDataTable.LoadSynchronous();
}
