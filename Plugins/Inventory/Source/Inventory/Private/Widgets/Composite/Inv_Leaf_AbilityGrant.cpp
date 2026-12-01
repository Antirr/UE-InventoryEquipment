#include "Widgets/Composite/Inv_Leaf_AbilityGrant.h"
#include "ViewModels/Fragments/Inv_FragmentVMs.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Components/SizeBox.h"

void UInv_Leaf_AbilityGrant::SetViewModel_Implementation(UInv_FragmentVM* InViewModel)
{
	Super::SetViewModel_Implementation(InViewModel);

	UInv_AbilityGrantVM* AbilityVM = Cast<UInv_AbilityGrantVM>(InViewModel);
	if (!AbilityVM)
	{
		return;
	}

	// Set icon
	if (Image_Icon)
	{
		Image_Icon->SetBrush(AbilityVM->AbilityIcon);
	}

	// Set icon size box
	if (SizeBox_Icon)
	{
		// Use icon size from brush if valid, otherwise use default
		FVector2D Size = AbilityVM->AbilityIcon.ImageSize;
		if (Size.IsNearlyZero())
		{
			Size = IconSize;
		}
		SizeBox_Icon->SetWidthOverride(Size.X);
		SizeBox_Icon->SetHeightOverride(Size.Y);
	}

	// Set ability name
	if (Text_AbilityName)
	{
		Text_AbilityName->SetText(AbilityVM->AbilityName);
	}

	// Set ability level (hide if level <= 1)
	if (Text_AbilityLevel)
	{
		FText LevelText = AbilityVM->GetLevelText();
		if (LevelText.IsEmpty())
		{
			Text_AbilityLevel->SetVisibility(ESlateVisibility::Collapsed);
		}
		else
		{
			Text_AbilityLevel->SetText(LevelText);
			Text_AbilityLevel->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		}
	}

	// Set ability description
	if (Text_AbilityDescription)
	{
		if (AbilityVM->AbilityDescription.IsEmpty())
		{
			Text_AbilityDescription->SetVisibility(ESlateVisibility::Collapsed);
		}
		else
		{
			Text_AbilityDescription->SetText(AbilityVM->AbilityDescription);
			Text_AbilityDescription->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		}
	}
}
