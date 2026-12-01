#pragma once

#include "CoreMinimal.h"
#include "ViewModels/Inv_ViewModelBase.h"
#include "GameplayTagContainer.h"
#include "Inv_FragmentVM.generated.h"

class UInv_Leaf;

/**
 * Base class for fragment ViewModels.
 *
 * Design:
 * - Each item fragment can create one or more FragmentVMs
 * - FragmentVMs specify which Leaf widget class to use for display
 * - Fragments specify which container tag their VM targets
 * - FragmentContainer creates the appropriate Leaf and binds to the VM
 *
 * Lifecycle:
 * - Created by fragments during Assimilate()
 * - Owned by the ItemDescriptionWidget
 * - Destroyed when item description is cleared/changed
 */
UCLASS(Abstract, BlueprintType)
class INVENTORY_API UInv_FragmentVM : public UInv_ViewModelBase
{
	GENERATED_BODY()

public:
	/**
	 * Get the Leaf widget class that should display this ViewModel.
	 * Subclasses override to return their specific Leaf type.
	 * Returns nullptr if no default class - FragmentContainer will skip it.
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Fragment")
	TSubclassOf<UInv_Leaf> GetLeafClass() const;

	/**
	 * The fragment tag identifying which FragmentContainer this VM targets.
	 * Set by the source fragment (e.g., FragmentTags::IconFragment).
	 * FragmentContainers match on this tag.
	 */
	UPROPERTY(BlueprintReadOnly, Category = "Fragment")
	FGameplayTag FragmentTag;

	/**
	 * Optional sort priority within the container.
	 * Lower values appear first. Default is 0.
	 */
	UPROPERTY(BlueprintReadOnly, Category = "Fragment")
	int32 SortPriority = 0;

protected:
	/**
	 * Default Leaf class for this VM type.
	 * Set in subclass constructors or via Blueprint.
	 * Can be overridden per-instance in Blueprint.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Fragment")
	TSubclassOf<UInv_Leaf> DefaultLeafClass;
};
