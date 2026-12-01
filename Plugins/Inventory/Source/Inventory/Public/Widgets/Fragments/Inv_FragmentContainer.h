#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GameplayTagContainer.h"
#include "CommonUI/Public/CommonTextBlock.h"
#include "Inv_FragmentContainer.generated.h"

class UPanelWidget;
class UInv_FragmentVM;
class UInv_ItemVM;
class UInv_Leaf;

/**
 * Container widget that holds fragment Leaf widgets matching its ContainerTag.
 * Placed in ItemDescriptionWidget and populated dynamically.
 *
 * Each FragmentVM knows its own Leaf class (via GetLeafClass()).
 * This container simply creates the Leaf and binds it to the VM.
 */
UCLASS()
class INVENTORY_API UInv_FragmentContainer : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Get the container tag this widget represents */
	UFUNCTION(BlueprintPure, Category = "Fragment Container")
	FGameplayTag GetContainerTag() const { return ContainerTag; }

	/** Clear all fragment widgets from this container */
	UFUNCTION(BlueprintCallable, Category = "Fragment Container")
	void ClearFragments();

	/**
	 * Add a Leaf widget for the given ViewModel.
	 * Uses FragmentVM->GetLeafClass() to determine which Leaf to create.
	 */
	UFUNCTION(BlueprintCallable, Category = "Fragment Container")
	UInv_Leaf* AddFragmentLeaf(UInv_FragmentVM* FragmentVM);

	/**
	 * Populate this container with fragment VMs.
	 * Filters by ContainerTag and creates Leaf widgets for matching fragments.
	 */
	UFUNCTION(BlueprintCallable, Category = "Fragment Container")
	void PopulateFromFragments(const TArray<UInv_FragmentVM*>& Fragments);

	/**
	 * Set the ItemVM to display fragments from.
	 * Gets FragmentVMs matching this container's tag and creates Leaf widgets.
	 * @param ItemVM The ItemVM to get fragments from (pass nullptr to clear)
	 */
	UFUNCTION(BlueprintCallable, Category = "Fragment Container")
	void SetItemVM(UInv_ItemVM* ItemVM);

protected:
	/**
	 * The FragmentTag this container accepts.
	 * Fragments whose FragmentTag matches this will be displayed here.
	 * Examples: FragmentTags::TextFragment, FragmentTags::DescriptionFragment
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta=(Categories = "FragmentTags"), Category = "Fragment Container")
	FGameplayTag ContainerTag;

	/**
	 * The Leaf widget class to create for all fragments in this container.
	 * All fragments will use this same Leaf type for visual consistency.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fragment Container")
	TSubclassOf<UInv_Leaf> LeafWidgetClass;

	/**
	 * CommonUI text style to apply to all Leaf widgets in this container.
	 * Provides consistent styling (font, color, size) across all children.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fragment Container|Style")
	TSubclassOf<UCommonTextStyle> TextStyleClass;

	/**
	 * Blueprint event to get the panel widget that will contain fragment widgets.
	 * This allows Blueprint to define its own container (VerticalBox, HorizontalBox, etc.)
	 */
	UFUNCTION(BlueprintImplementableEvent, Category = "Fragment Container")
	UPanelWidget* GetFragmentPanel();

private:
	/** Currently displayed Leaf widgets */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UInv_Leaf>> FragmentLeaves;
};
