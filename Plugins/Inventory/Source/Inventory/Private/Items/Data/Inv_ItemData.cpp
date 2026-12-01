#include "Items/Data/Inv_ItemData.h"
#include "Settings/Inv_DeveloperSettings.h"
#include "Items/Data/Inv_ItemFragmentPreset.h"
#include "Items/Fragments/Inv_ItemFragment.h"

#if WITH_EDITOR
void FInv_ItemData::OnDataTableChanged(const UDataTable* InDataTable, const FName InRowName)
{
	Super::OnDataTableChanged(InDataTable, InRowName);

	// Auto-populate ItemName from DataTable RowName
	ItemManifest.SetItemName(InRowName);

	// Only rebuild fragments when ItemType actually changes
	if (CachedItemType != ItemType)
	{
		RebuildFragmentsFromPresets();
		CachedItemType = ItemType;
	}
}

void FInv_ItemData::RebuildFragmentsFromPresets()
{
	TArray<TInstancedStruct<FInv_ItemFragment>>& Fragments = ItemManifest.GetFragmentsMutable();

	// Step 1: Remove fragments that came from old presets
	for (int32 i = Fragments.Num() - 1; i >= 0; --i)
	{
		if (Fragments[i].IsValid())
		{
			const FGameplayTag& Tag = Fragments[i].Get().GetFragmentTag();
			if (PresetFragmentTags.Contains(Tag))
			{
				Fragments.RemoveAt(i);
			}
		}
	}

	// Clear the preset tracking array
	PresetFragmentTags.Empty();

	const UInv_DeveloperSettings* Settings = UInv_DeveloperSettings::Get();
	if (!Settings)
	{
		return;
	}

	// Step 2: Collect all preset fragment tags for the new ItemType
	TArray<TInstancedStruct<FInv_ItemFragment>> NewPresetFragments;

	// Add global defaults
	for (const TInstancedStruct<FInv_ItemFragment>& Fragment : Settings->DefaultItemFragments)
	{
		if (Fragment.IsValid())
		{
			NewPresetFragments.Add(Fragment);
		}
	}

	// Add matching tag presets (sorted by priority)
	TArray<UInv_ItemFragmentPreset*> MatchingPresets = Settings->GetMatchingPresets(ItemType);
	for (UInv_ItemFragmentPreset* Preset : MatchingPresets)
	{
		if (Preset)
		{
			for (const TInstancedStruct<FInv_ItemFragment>& Fragment : Preset->GetPresetFragments())
			{
				if (Fragment.IsValid())
				{
					NewPresetFragments.Add(Fragment);
				}
			}
		}
	}

	// Step 3: Insert preset fragments at the BEGINNING of ItemManifest (don't overwrite user-defined)
	// We insert in reverse order so the final order matches NewPresetFragments order
	int32 InsertIndex = 0;
	for (const TInstancedStruct<FInv_ItemFragment>& PresetFragment : NewPresetFragments)
	{
		if (!PresetFragment.IsValid())
		{
			continue;
		}

		const FGameplayTag& PresetTag = PresetFragment.Get().GetFragmentTag();

		// Check if user already has a fragment with this tag
		bool bUserHasFragment = false;
		for (const TInstancedStruct<FInv_ItemFragment>& ExistingFragment : Fragments)
		{
			if (ExistingFragment.IsValid() && ExistingFragment.Get().GetFragmentTag() == PresetTag)
			{
				bUserHasFragment = true;
				break;
			}
		}

		if (!bUserHasFragment)
		{
			// Insert preset fragment at the current insert position (keeps presets at top)
			Fragments.Insert(PresetFragment, InsertIndex);
			PresetFragmentTags.AddUnique(PresetTag);
			InsertIndex++;
		}
	}
}
#endif
