// Fill out your copyright notice in the Description page of Project Settings.


#include "Widgets/ItemDescription/Inv_ItemDescription.h"

#include "Components/SizeBox.h"
#include "Widgets/Fragments/Inv_FragmentContainer.h"
#include "ViewModels/Inv_ItemVM.h"
#include "ViewModels/Fragments/Inv_FragmentVMs.h"
#include "Blueprint/WidgetTree.h"

DEFINE_LOG_CATEGORY_STATIC(LogItemDescription, Log, All);

void UInv_ItemDescription::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	// Find all FragmentContainers in this widget tree
	FindFragmentContainers();

	UE_LOG(LogItemDescription, Log, TEXT("NativeOnInitialized: Found %d FragmentContainers"), FragmentContainers.Num());
}

FVector2D UInv_ItemDescription::GetBoxSize() const
{
	return SizeBox_Root->GetDesiredSize();
}

void UInv_ItemDescription::SetVisibility(ESlateVisibility InVisibility)
{
	UE_LOG(LogItemDescription, Log, TEXT("%s::SetVisibility: %s -> %s"),
		*GetName(),
		*UEnum::GetValueAsString(GetVisibility()),
		*UEnum::GetValueAsString(InVisibility));

	// Only collapse children when hiding - not when showing
	if (InVisibility == ESlateVisibility::Collapsed || InVisibility == ESlateVisibility::Hidden)
	{
		for (auto Child : GetChildren())
		{
			Child->Collapse();
		}
	}
	Super::SetVisibility(InVisibility);
}

void UInv_ItemDescription::SetItemVM(UInv_ItemVM* ItemVM)
{
	UE_LOG(LogItemDescription, Log, TEXT("%s::SetItemVM: ItemVM=%s, FragmentContainers=%d"),
		*GetName(),
		ItemVM ? *ItemVM->GetName() : TEXT("NULL"),
		FragmentContainers.Num());

	CurrentItemVM = ItemVM;

	// Update each FragmentContainer with the new ItemVM
	for (UInv_FragmentContainer* Container : FragmentContainers)
	{
		if (Container)
		{
			Container->SetItemVM(ItemVM);
		}
	}

	UE_LOG(LogItemDescription, Log, TEXT("%s::SetItemVM: Completed updating %d containers"), *GetName(), FragmentContainers.Num());
}

void UInv_ItemDescription::FindFragmentContainers()
{
	FragmentContainers.Empty();

	// Use WidgetTree to find all FragmentContainer widgets
	if (WidgetTree)
	{
		WidgetTree->ForEachWidget([this](UWidget* Widget)
		{
			if (UInv_FragmentContainer* Container = Cast<UInv_FragmentContainer>(Widget))
			{
				FragmentContainers.Add(Container);
			}
		});
	}
}

void UInv_ItemDescription::SetComparisonItem(UInv_ItemVM* EquippedItemVM)
{
	ComparisonItemVM = EquippedItemVM;
	ApplyComparisonColors();
}

void UInv_ItemDescription::ClearComparison()
{
	ComparisonItemVM = nullptr;

	// Clear comparison colors from all modifier VMs in the current item
	if (CurrentItemVM)
	{
		TArray<UInv_ModifierContainerVM*> ModifierContainers = CurrentItemVM->GetFragmentsOfType<UInv_ModifierContainerVM>();
		for (UInv_ModifierContainerVM* Container : ModifierContainers)
		{
			if (Container)
			{
				Container->ClearComparison();
			}
		}
	}
}

void UInv_ItemDescription::ApplyComparisonColors()
{
	if (!CurrentItemVM || !ComparisonItemVM)
	{
		return;
	}

	// Get all modifier containers from both items
	TArray<UInv_ModifierContainerVM*> CurrentModifierContainers = CurrentItemVM->GetFragmentsOfType<UInv_ModifierContainerVM>();
	TArray<UInv_ModifierContainerVM*> EquippedModifierContainers = ComparisonItemVM->GetFragmentsOfType<UInv_ModifierContainerVM>();

	// For each container in the current item, find matching container in equipped and compare
	for (UInv_ModifierContainerVM* CurrentContainer : CurrentModifierContainers)
	{
		if (!CurrentContainer)
		{
			continue;
		}

		// Try to find a matching container in the equipped item (match by consumable flag for now)
		for (UInv_ModifierContainerVM* EquippedContainer : EquippedModifierContainers)
		{
			if (EquippedContainer && EquippedContainer->bIsConsumable == CurrentContainer->bIsConsumable)
			{
				// Collect all modifiers from equipped container
				TArray<UInv_LabeledValueVM*> EquippedModifiers;
				for (UInv_LabeledValueVM* Modifier : EquippedContainer->ModifierVMs)
				{
					if (Modifier)
					{
						EquippedModifiers.Add(Modifier);
					}
				}

				// Apply comparison
				CurrentContainer->SetComparisonValues(EquippedModifiers);
				break;
			}
		}
	}
}
