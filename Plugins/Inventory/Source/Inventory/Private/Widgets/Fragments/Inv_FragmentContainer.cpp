#include "Widgets/Fragments/Inv_FragmentContainer.h"
#include "Widgets/Composite/Inv_Leaf.h"
#include "ViewModels/Fragments/Inv_FragmentVM.h"
#include "ViewModels/Inv_ItemVM.h"
#include "Components/PanelWidget.h"

DEFINE_LOG_CATEGORY_STATIC(LogFragmentContainer, Log, All);

void UInv_FragmentContainer::ClearFragments()
{
	UPanelWidget* Panel = GetFragmentPanel();
	if (Panel)
	{
		Panel->ClearChildren();
	}

	FragmentLeaves.Empty();
}

UInv_Leaf* UInv_FragmentContainer::AddFragmentLeaf(UInv_FragmentVM* FragmentVM)
{
	if (!FragmentVM)
	{
		UE_LOG(LogFragmentContainer, Warning, TEXT("AddFragmentLeaf: FragmentVM is null"));
		return nullptr;
	}

	// Use the container's LeafWidgetClass for all fragments
	if (!LeafWidgetClass)
	{
		UE_LOG(LogFragmentContainer, Warning, TEXT("AddFragmentLeaf: LeafWidgetClass is not set on container %s"),
			*GetName());
		return nullptr;
	}

	UPanelWidget* Panel = GetFragmentPanel();
	if (!Panel)
	{
		UE_LOG(LogFragmentContainer, Warning, TEXT("AddFragmentLeaf: GetFragmentPanel() returned null - implement in Blueprint"));
		return nullptr;
	}

	UInv_Leaf* Leaf = CreateWidget<UInv_Leaf>(this, LeafWidgetClass);
	if (Leaf)
	{
		// Apply the container's text style first
		if (TextStyleClass)
		{
			Leaf->SetTextStyle(TextStyleClass);
		}

		// Then set the ViewModel for data binding
		Leaf->SetViewModel(FragmentVM);
		Panel->AddChild(Leaf);
		FragmentLeaves.Add(Leaf);

		UE_LOG(LogFragmentContainer, Verbose, TEXT("AddFragmentLeaf: Created %s for %s"),
			*LeafWidgetClass->GetName(), *FragmentVM->GetClass()->GetName());
	}

	return Leaf;
}

void UInv_FragmentContainer::PopulateFromFragments(const TArray<UInv_FragmentVM*>& Fragments)
{
	ClearFragments();

	// Filter fragments for this container
	TArray<UInv_FragmentVM*> MatchingFragments;
	for (UInv_FragmentVM* Fragment : Fragments)
	{
		if (Fragment && Fragment->FragmentTag.MatchesTag(ContainerTag))
		{
			MatchingFragments.Add(Fragment);
		}
	}

	UE_LOG(LogFragmentContainer, Log, TEXT("PopulateFromFragments: %d/%d fragments match ContainerTag %s"),
		MatchingFragments.Num(), Fragments.Num(), *ContainerTag.ToString());

	// Sort by priority
	MatchingFragments.Sort([](const UInv_FragmentVM& A, const UInv_FragmentVM& B)
	{
		return A.SortPriority < B.SortPriority;
	});

	// Create Leaf widgets
	for (UInv_FragmentVM* Fragment : MatchingFragments)
	{
		AddFragmentLeaf(Fragment);
	}
}

void UInv_FragmentContainer::SetItemVM(UInv_ItemVM* ItemVM)
{
	ClearFragments();

	if (!ItemVM)
	{
		// No ItemVM - collapse the container
		SetVisibility(ESlateVisibility::Collapsed);
		UE_LOG(LogFragmentContainer, Log, TEXT("SetItemVM: ItemVM is null, collapsing container %s"), *GetName());
		return;
	}

	// Get FragmentVMs that match our ContainerTag
	TArray<UInv_FragmentVM*> MatchingFragments = ItemVM->GetFragmentsForContainer(ContainerTag);

	UE_LOG(LogFragmentContainer, Log, TEXT("SetItemVM: %d fragments match ContainerTag %s"),
		MatchingFragments.Num(), *ContainerTag.ToString());

	// If no matching fragments, collapse the container
	if (MatchingFragments.Num() == 0)
	{
		SetVisibility(ESlateVisibility::Collapsed);
		UE_LOG(LogFragmentContainer, Log, TEXT("SetItemVM: No matching fragments, collapsing container %s"), *GetName());
		return;
	}

	// Check if GetFragmentPanel is implemented
	UPanelWidget* Panel = GetFragmentPanel();
	if (!Panel)
	{
		UE_LOG(LogFragmentContainer, Error, TEXT("SetItemVM: GetFragmentPanel() returned null for %s - MUST implement GetFragmentPanel in Blueprint!"),
			*GetName());
		return;
	}

	// We have matching fragments - make sure container is visible
	SetVisibility(ESlateVisibility::SelfHitTestInvisible);

	// Create Leaf for each matching FragmentVM
	for (UInv_FragmentVM* FragmentVM : MatchingFragments)
	{
		UInv_Leaf* Leaf = AddFragmentLeaf(FragmentVM);
		if (Leaf)
		{
			UE_LOG(LogFragmentContainer, Log, TEXT("  Created leaf %s for fragment %s"),
				*Leaf->GetClass()->GetName(), *FragmentVM->GetClass()->GetName());
		}
	}
}
