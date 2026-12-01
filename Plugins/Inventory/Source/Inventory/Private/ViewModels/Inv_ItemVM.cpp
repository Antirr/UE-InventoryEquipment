#include "ViewModels/Inv_ItemVM.h"
#include "ViewModels/Fragments/Inv_FragmentVM.h"
#include "ViewModels/Fragments/Inv_FragmentVMs.h"
#include "Items/Inv_InventoryItem.h"
#include "Items/Manifest/Inv_ItemManifest.h"
#include "Items/Fragments/Inv_ItemFragment.h"
#include "Items/Fragments/Inv_FragmentTags.h"
#include "Items/Fragments/Inv_ItemDynamicFragment.h"
#include "Utilities/Inv_CategoryUtils.h"
#include "Engine/Texture2D.h"
#include "Components/SlateWrapperTypes.h"

void UInv_ItemVM::InitializeFromItem(UInv_InventoryItem* InItem)
{
	if (!InItem)
	{
		return;
	}

	SourceItem = InItem;
	Initialize(InItem);

	const FInv_ItemManifest& Manifest = InItem->GetItemManifest();
	ExtractFragmentData(Manifest);

	// Create fragment ViewModels from all fragments
	CreateFragmentViewModels(Manifest);
}

UInv_InventoryItem* UInv_ItemVM::GetInventoryItem() const
{
	return SourceItem.Get();
}

void UInv_ItemVM::RefreshFromSource()
{
	if (UInv_InventoryItem* Item = SourceItem.Get())
	{
		const FInv_ItemManifest& Manifest = Item->GetItemManifest();
		ExtractFragmentData(Manifest);
	}
}

void UInv_ItemVM::ExtractFragmentData(const FInv_ItemManifest& Manifest)
{
	// Extract base manifest data
	ItemType = Manifest.GetItemType();

	// Derive CategoryTag from ItemType using the utility function
	CategoryTag = UInv_CategoryUtils::GetCategoryFromItemType(ItemType);

	// Extract Grid Fragment
	if (const FInv_GridFragment* GridFrag = Manifest.GetFragmentOfType<FInv_GridFragment>())
	{
		GridSize = GridFrag->GetGridSize();
		GridPadding = GridFrag->GetGridPadding();
	}

	// Extract Image Fragment
	if (const FInv_ImageFragment* ImageFrag = Manifest.GetFragmentOfType<FInv_ImageFragment>())
	{
		Icon = ImageFrag->GetIcon();
	}

	// Extract Stackable Fragment
	if (const FInv_StackableFragment* StackFrag = Manifest.GetFragmentOfType<FInv_StackableFragment>())
	{
		bIsStackable = true;
		MaxStackSize = StackFrag->GetMaxStackSize();
		StackCount = StackFrag->GetStackSize();
	}
	else
	{
		bIsStackable = false;
		MaxStackSize = 1;
		StackCount = 1;
	}

	// Update stack count and slot index from inventory item
	if (UInv_InventoryItem* Item = SourceItem.Get())
	{
		StackCount = Item->GetTotalStackSize();
		SlotIndex = Item->GetGridIndex();
	}

	// Extract Equipment Fragment
	if (const FInv_EquipmentFragment* EquipFrag = Manifest.GetFragmentOfType<FInv_EquipmentFragment>())
	{
		bIsEquipment = true;
		bIsEquipped = EquipFrag->bEquipped;
		UE_LOG(LogTemp, Log, TEXT("ItemVM::ExtractFragmentData - Found EquipmentFragment! bIsEquipment=true, bIsEquipped=%s"),
			bIsEquipped ? TEXT("true") : TEXT("false"));
	}
	else
	{
		bIsEquipment = false;
		bIsEquipped = false;
		UE_LOG(LogTemp, Log, TEXT("ItemVM::ExtractFragmentData - NO EquipmentFragment found. ItemType=%s"),
			*ItemType.ToString());
	}

	// Extract Consumable Fragment
	bIsConsumable = Manifest.GetFragmentOfType<FInv_ConsumableFragment>() != nullptr;
	UE_LOG(LogTemp, Log, TEXT("ItemVM::ExtractFragmentData - bIsConsumable=%s, ItemType=%s"),
		bIsConsumable ? TEXT("true") : TEXT("false"), *ItemType.ToString());

	// Extract Rarity Fragment
	if (const FInv_TextFragment* RarityFrag = Manifest.GetFragmentOfTypeWithTag<FInv_TextFragment>(FragmentTags::ItemRarityFragment))
	{
		RarityTag = RarityFrag->GetFragmentTag();
	}
	else
	{
		RarityTag = FGameplayTag::EmptyTag;
	}

	// Extract Stat Modifiers from labeled number fragments
	StatModifiers.Empty();
	TArray<const FInv_LabeledNumberFragment*> LabeledFragments = Manifest.GetAllFragmentsOfType<FInv_LabeledNumberFragment>();
	for (const FInv_LabeledNumberFragment* LabeledFrag : LabeledFragments)
	{
		FInv_StatModifierDisplay StatMod;
		StatMod.Value = LabeledFrag->GetValue();
		StatMod.ModifierTag = LabeledFrag->GetFragmentTag();
		StatModifiers.Add(StatMod);
	}

	// Broadcast all stored property changes
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(CategoryTag);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(ItemType);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GridSize);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GridPadding);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(Icon);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(SlotIndex);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(bIsStackable);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(StackCount);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(MaxStackSize);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(bIsEquipment);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(bIsEquipped);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(bIsConsumable);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(Weight);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(RarityTag);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(StatModifiers);

	// Broadcast all derived getter notifications
	BroadcastDerivedGetters();
}

void UInv_ItemVM::BroadcastDerivedGetters()
{
	// Text getters
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetDisplayName);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetFlavorText);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetStackCountText);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetStackInfoText);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetWeightText);

	// Visual getters
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetIconDimensions);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetIconBrush);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetRarityColor);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetRarityBrush);

	// Visibility getters
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetStackCountVisibility);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetRarityVisibility);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetEquippedIndicatorVisibility);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetConsumableIndicatorVisibility);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetWeightVisibility);
}

// ============================================
// Text Getters
// ============================================

FText UInv_ItemVM::GetDisplayName() const
{
	if (UInv_InventoryItem* Item = SourceItem.Get())
	{
		const FInv_ItemManifest& Manifest = Item->GetItemManifest();
		if (const FInv_TextFragment* NameFrag = Manifest.GetFragmentOfTypeWithTag<FInv_TextFragment>(FragmentTags::TextFragment))
		{
			return NameFrag->GetText();
		}
	}
	return FText::GetEmpty();
}

FText UInv_ItemVM::GetFlavorText() const
{
	if (UInv_InventoryItem* Item = SourceItem.Get())
	{
		const FInv_ItemManifest& Manifest = Item->GetItemManifest();
		if (const FInv_TextFragment* FlavorFrag = Manifest.GetFragmentOfTypeWithTag<FInv_TextFragment>(FragmentTags::DescriptionFragment))
		{
			return FlavorFrag->GetText();
		}
	}
	return FText::GetEmpty();
}

FText UInv_ItemVM::GetStackCountText() const
{
	if (!bIsStackable || StackCount <= 1)
	{
		return FText::GetEmpty();
	}
	return FText::Format(NSLOCTEXT("Inventory", "StackCount", "x{0}"), FText::AsNumber(StackCount));
}

FText UInv_ItemVM::GetStackInfoText() const
{
	if (!bIsStackable)
	{
		return FText::GetEmpty();
	}
	return FText::Format(NSLOCTEXT("Inventory", "StackInfo", "{0}/{1}"), FText::AsNumber(StackCount), FText::AsNumber(MaxStackSize));
}

FText UInv_ItemVM::GetWeightText() const
{
	if (Weight <= 0.f)
	{
		return FText::GetEmpty();
	}
	FNumberFormattingOptions NumberFormat = FNumberFormattingOptions::DefaultWithGrouping();
	NumberFormat.SetMaximumFractionalDigits(1);
	return FText::Format(NSLOCTEXT("Inventory", "Weight", "{0} kg"), FText::AsNumber(Weight, &NumberFormat));
}

// ============================================
// Visual Getters
// ============================================

FVector2D UInv_ItemVM::GetIconDimensions() const
{
	if (UInv_InventoryItem* Item = SourceItem.Get())
	{
		const FInv_ItemManifest& Manifest = Item->GetItemManifest();
		if (const FInv_ImageFragment* ImageFrag = Manifest.GetFragmentOfType<FInv_ImageFragment>())
		{
			return ImageFrag->GetIconDimensions();
		}
	}
	return FVector2D(44.f, 44.f);
}

FSlateBrush UInv_ItemVM::GetIconBrush() const
{
	FSlateBrush Brush;
	if (Icon)
	{
		Brush.SetResourceObject(Icon);
		Brush.ImageSize = FVector2D(Icon->GetSizeX(), Icon->GetSizeY());
		Brush.DrawAs = ESlateBrushDrawType::Image;
		Brush.Tiling = ESlateBrushTileType::NoTile;
		Brush.ImageType = ESlateBrushImageType::FullColor;
	}
	return Brush;
}

FLinearColor UInv_ItemVM::GetRarityColor() const
{
	if (!RarityTag.IsValid())
	{
		return FLinearColor::White;
	}

	// Map rarity to color based on tag
	FString RarityString = RarityTag.ToString();
	if (RarityString.Contains(TEXT("Common")))
	{
		return FLinearColor::White;
	}
	else if (RarityString.Contains(TEXT("Uncommon")))
	{
		return FLinearColor::Green;
	}
	else if (RarityString.Contains(TEXT("Rare")))
	{
		return FLinearColor::Blue;
	}
	else if (RarityString.Contains(TEXT("Epic")))
	{
		return FLinearColor(0.5f, 0.0f, 1.0f); // Purple
	}
	else if (RarityString.Contains(TEXT("Legendary")))
	{
		return FLinearColor(1.0f, 0.5f, 0.0f); // Orange
	}

	return FLinearColor::White;
}

FSlateBrush UInv_ItemVM::GetRarityBrush() const
{
	FSlateBrush Brush;
	Brush.TintColor = FSlateColor(GetRarityColor());
	Brush.DrawAs = ESlateBrushDrawType::Box;
	return Brush;
}

// ============================================
// Visibility Getters
// ============================================

ESlateVisibility UInv_ItemVM::GetStackCountVisibility() const
{
	if (bIsStackable && StackCount > 1)
	{
		return ESlateVisibility::HitTestInvisible;
	}
	return ESlateVisibility::Collapsed;
}

ESlateVisibility UInv_ItemVM::GetRarityVisibility() const
{
	if (RarityTag.IsValid())
	{
		return ESlateVisibility::HitTestInvisible;
	}
	return ESlateVisibility::Collapsed;
}

ESlateVisibility UInv_ItemVM::GetEquippedIndicatorVisibility() const
{
	if (bIsEquipped)
	{
		return ESlateVisibility::HitTestInvisible;
	}
	return ESlateVisibility::Collapsed;
}

ESlateVisibility UInv_ItemVM::GetConsumableIndicatorVisibility() const
{
	if (bIsConsumable)
	{
		return ESlateVisibility::HitTestInvisible;
	}
	return ESlateVisibility::Collapsed;
}

ESlateVisibility UInv_ItemVM::GetWeightVisibility() const
{
	if (Weight > 0.f)
	{
		return ESlateVisibility::HitTestInvisible;
	}
	return ESlateVisibility::Collapsed;
}

// ============================================
// Position Management
// ============================================

void UInv_ItemVM::UpdateSlotIndex(int32 NewIndex)
{
	if (SlotIndex != NewIndex)
	{
		SlotIndex = NewIndex;

		// Write back to the authoritative source (replicated)
		if (UInv_InventoryItem* Item = SourceItem.Get())
		{
			Item->SetGridIndex(NewIndex);
		}

		UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(SlotIndex);
	}
}

FIntPoint UInv_ItemVM::GetGridPosition(int32 Columns) const
{
	if (SlotIndex == INDEX_NONE || Columns <= 0)
	{
		return FIntPoint::ZeroValue;
	}
	return FIntPoint(SlotIndex % Columns, SlotIndex / Columns);
}

// ============================================
// Fragment ViewModel Management
// ============================================

TArray<UInv_FragmentVM*> UInv_ItemVM::GetFragmentsForContainer(const FGameplayTag& ContainerTag) const
{
	TArray<UInv_FragmentVM*> Result;
	for (UInv_FragmentVM* Fragment : FragmentVMs)
	{
		if (Fragment && Fragment->FragmentTag.MatchesTag(ContainerTag))
		{
			Result.Add(Fragment);
		}
	}

	// Sort by priority
	Result.Sort([](const UInv_FragmentVM& A, const UInv_FragmentVM& B)
	{
		return A.SortPriority < B.SortPriority;
	});

	return Result;
}

void UInv_ItemVM::AddFragmentVM(UInv_FragmentVM* FragmentVM)
{
	if (FragmentVM)
	{
		FragmentVMs.Add(FragmentVM);

		// Cache SetMembershipVM for easy access
		if (UInv_SetMembershipVM* SetVM = Cast<UInv_SetMembershipVM>(FragmentVM))
		{
			SetMembershipVM = SetVM;
			UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(SetMembershipVM);
		}

		UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(FragmentVMs);
	}
}

void UInv_ItemVM::CreateFragmentViewModels(const FInv_ItemManifest& Manifest)
{
	// Clear existing fragment VMs
	FragmentVMs.Empty();
	SetMembershipVM = nullptr;

	// Create ItemType TextVM from the manifest's ItemType (not a fragment)
	if (ItemType.IsValid())
	{
		UInv_TextVM* ItemTypeVM = NewObject<UInv_TextVM>(this);
		// Get the last part of the tag as the display name (e.g., "Axe" from "Inventory.Item.Weapon.Axe")
		FString ItemTypeString = ItemType.ToString();
		int32 LastDotIndex;
		if (ItemTypeString.FindLastChar('.', LastDotIndex))
		{
			ItemTypeString = ItemTypeString.RightChop(LastDotIndex + 1);
		}
		ItemTypeVM->SetTextData(
			FText::FromString(ItemTypeString),
			EInv_TextStyle::Subtitle,
			FragmentTags::ItemTypeFragment,
			5 // Low sort priority - appears near top
		);
		FragmentVMs.Add(ItemTypeVM);
	}

	// Let the manifest iterate and create VMs from static struct fragments
	Manifest.Assimilate(this);

	// Create VMs from dynamic fragments (timers, perishables, etc.)
	if (UInv_InventoryItem* Item = SourceItem.Get())
	{
		for (UInv_DynamicFragment* DynamicFrag : Item->GetDynamicFragments())
		{
			if (DynamicFrag)
			{
				if (UInv_FragmentVM* FragmentVM = DynamicFrag->CreateFragmentVM(this))
				{
					FragmentVMs.Add(FragmentVM);
				}
			}
		}
	}

	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(FragmentVMs);
}
