#include "Items/Data/Inv_ItemFragmentPreset.h"
#include "Settings/Inv_DeveloperSettings.h"

#if WITH_EDITOR
void UInv_ItemFragmentPreset::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	const FName PropertyName = PropertyChangedEvent.GetPropertyName();

	// When PresetFragments changes, refresh all DataTable rows that might use this preset
	if (PropertyName == GET_MEMBER_NAME_CHECKED(UInv_ItemFragmentPreset, PresetFragments) ||
		PropertyName == GET_MEMBER_NAME_CHECKED(UInv_ItemFragmentPreset, bOverwriteExisting) ||
		PropertyName == GET_MEMBER_NAME_CHECKED(UInv_ItemFragmentPreset, MergePriority))
	{
		const UInv_DeveloperSettings* Settings = UInv_DeveloperSettings::Get();
		if (Settings)
		{
			Settings->RefreshAllItemDataRows();
		}
	}
}
#endif
