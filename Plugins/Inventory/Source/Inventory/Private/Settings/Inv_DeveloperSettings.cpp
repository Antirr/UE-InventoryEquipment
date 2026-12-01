#include "Settings/Inv_DeveloperSettings.h"
#include "Items/Data/Inv_ItemData.h"
#include "Items/Data/Inv_ItemFragmentPreset.h"
#include "Items/Manifest/Inv_ItemManifest.h"
#include "Items/Fragments/Inv_ItemFragment.h"
#include "Engine/Texture2D.h"

UInv_DeveloperSettings::UInv_DeveloperSettings()
{
	// Default paths - these will be overridden by config
	// Users should set these in Project Settings > Game > Inventory Settings

	// Initialize Quality multipliers (EInv_ItemQuality: Poor, Normal, Fine, Superior, Exceptional, Masterwork, Perfect)
	QualityMultipliers = { 0.7f, 1.0f, 1.1f, 1.2f, 1.35f, 1.5f, 1.75f };

	// Initialize Scaling grade multipliers (EInv_ScalingGrade: None, E, D, C, B, A, S)
	ScalingGradeMultipliers = { 0.0f, 0.25f, 0.5f, 0.75f, 1.0f, 1.25f, 1.5f };
}

const UInv_DeveloperSettings* UInv_DeveloperSettings::Get()
{
	return GetDefault<UInv_DeveloperSettings>();
}

UTexture2D* UInv_DeveloperSettings::GetEmptySlotIcon(const FGameplayTag& EquipmentTypeTag) const
{
	// First try to find a specific icon for this equipment type
	if (EquipmentTypeTag.IsValid())
	{
		if (const TSoftObjectPtr<UTexture2D>* FoundIcon = EquipmentSlotIcons.Find(EquipmentTypeTag))
		{
			if (UTexture2D* LoadedIcon = FoundIcon->LoadSynchronous())
			{
				return LoadedIcon;
			}
		}
	}

	// Fall back to default icon
	return DefaultEmptySlotIcon.LoadSynchronous();
}

FLinearColor UInv_DeveloperSettings::GetRarityColor(const FGameplayTag& RarityTag) const
{
	if (RarityTag.IsValid())
	{
		if (const FLinearColor* FoundColor = RarityColors.Find(RarityTag))
		{
			return *FoundColor;
		}
	}

	return DefaultRarityColor;
}

float UInv_DeveloperSettings::GetRarityMultiplier(const FGameplayTag& RarityTag) const
{
	if (RarityTag.IsValid())
	{
		if (const float* FoundMultiplier = RarityMultipliers.Find(RarityTag))
		{
			return *FoundMultiplier;
		}
	}

	return DefaultRarityMultiplier;
}

float UInv_DeveloperSettings::GetQualityMultiplier(uint8 Quality) const
{
	if (QualityMultipliers.IsValidIndex(Quality))
	{
		return QualityMultipliers[Quality];
	}
	return DefaultQualityMultiplier;
}

float UInv_DeveloperSettings::GetScalingGradeMultiplier(uint8 Grade) const
{
	if (ScalingGradeMultipliers.IsValidIndex(Grade))
	{
		return ScalingGradeMultipliers[Grade];
	}
	return 0.0f;
}

void UInv_DeveloperSettings::MergeFragments(
	FInv_ItemManifest& Target,
	const TArray<TInstancedStruct<FInv_ItemFragment>>& SourceFragments,
	bool bOverwrite)
{
	TArray<TInstancedStruct<FInv_ItemFragment>>& TargetFragments = Target.GetFragmentsMutable();

	for (const TInstancedStruct<FInv_ItemFragment>& SourceFragment : SourceFragments)
	{
		if (!SourceFragment.IsValid())
		{
			continue;
		}

		const FInv_ItemFragment& Source = SourceFragment.Get();
		const FGameplayTag& SourceTag = Source.GetFragmentTag();

		// Check if target already has a fragment with same tag
		bool bFoundExisting = false;
		for (int32 i = 0; i < TargetFragments.Num(); ++i)
		{
			if (TargetFragments[i].IsValid() && TargetFragments[i].Get().GetFragmentTag() == SourceTag)
			{
				bFoundExisting = true;
				if (bOverwrite)
				{
					// Replace existing fragment
					TargetFragments[i] = SourceFragment;
				}
				// If not overwriting, skip this fragment
				break;
			}
		}

		if (!bFoundExisting)
		{
			// Add new fragment
			TargetFragments.Add(SourceFragment);
		}
	}
}

FInv_ItemManifest UInv_DeveloperSettings::BuildMergedManifest(const FInv_ItemData& ItemData)
{
	const UInv_DeveloperSettings* Settings = Get();
	if (!Settings)
	{
		return ItemData.ItemManifest;
	}

	// Start with a copy of the item's manifest
	FInv_ItemManifest Result = ItemData.ItemManifest;

	// Step 1: Merge GlobalDefaults (priority 0, does not overwrite)
	// We insert at the beginning, so item-defined fragments take precedence
	TArray<TInstancedStruct<FInv_ItemFragment>>& ResultFragments = Result.GetFragmentsMutable();
	TArray<TInstancedStruct<FInv_ItemFragment>> TempFragments = MoveTemp(ResultFragments);
	ResultFragments.Empty();

	// Add global defaults first
	for (const TInstancedStruct<FInv_ItemFragment>& GlobalFragment : Settings->DefaultItemFragments)
	{
		if (GlobalFragment.IsValid())
		{
			ResultFragments.Add(GlobalFragment);
		}
	}

	// Step 2: Merge TagPresets (by priority)
	TArray<UInv_ItemFragmentPreset*> MatchingPresets = Settings->GetMatchingPresets(ItemData.ItemType);
	for (UInv_ItemFragmentPreset* Preset : MatchingPresets)
	{
		if (Preset)
		{
			MergeFragments(Result, Preset->GetPresetFragments(), Preset->bOverwriteExisting);
		}
	}

	// Step 3: Merge ItemDefined fragments (highest priority, always overwrites)
	MergeFragments(Result, TempFragments, true);

	return Result;
}

TArray<UInv_ItemFragmentPreset*> UInv_DeveloperSettings::GetMatchingPresets(const FGameplayTag& ItemType) const
{
	TArray<TPair<int32, UInv_ItemFragmentPreset*>> PresetPairs;

	for (const auto& Pair : TagPresets)
	{
		// Check if the item type matches this preset's tag
		if (ItemType.MatchesTag(Pair.Key))
		{
			UInv_ItemFragmentPreset* Preset = Pair.Value.LoadSynchronous();
			if (Preset)
			{
				PresetPairs.Add(TPair<int32, UInv_ItemFragmentPreset*>(Preset->MergePriority, Preset));
			}
		}
	}

	// Sort by priority (ascending - lower priority first)
	PresetPairs.Sort([](const TPair<int32, UInv_ItemFragmentPreset*>& A, const TPair<int32, UInv_ItemFragmentPreset*>& B)
	{
		return A.Key < B.Key;
	});

	// Extract just the presets
	TArray<UInv_ItemFragmentPreset*> Result;
	Result.Reserve(PresetPairs.Num());
	for (const auto& Pair : PresetPairs)
	{
		Result.Add(Pair.Value);
	}

	return Result;
}

#if WITH_EDITOR
void UInv_DeveloperSettings::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	const FName PropertyName = PropertyChangedEvent.GetPropertyName();

	// Refresh all DataTable rows when fragment-related settings change
	if (PropertyName == GET_MEMBER_NAME_CHECKED(UInv_DeveloperSettings, DefaultItemFragments) ||
		PropertyName == GET_MEMBER_NAME_CHECKED(UInv_DeveloperSettings, TagPresets))
	{
		RefreshAllItemDataRows();
	}
}

void UInv_DeveloperSettings::RefreshAllItemDataRows() const
{
	UDataTable* DataTable = ItemDataTable.LoadSynchronous();
	if (!DataTable)
	{
		return;
	}

	// Iterate all rows and rebuild their preset fragments
	TArray<FName> RowNames = DataTable->GetRowNames();
	for (const FName& RowName : RowNames)
	{
		FInv_ItemData* ItemData = DataTable->FindRow<FInv_ItemData>(RowName, TEXT("RefreshAllItemDataRows"));
		if (ItemData)
		{
			ItemData->RebuildFragmentsFromPresets();
		}
	}

	// Mark DataTable as modified so it can be saved
	DataTable->MarkPackageDirty();
}
#endif
