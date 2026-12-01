// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/Composite/UInv_Composite.h"

#include "Inv_ItemDescription.generated.h"

class USizeBox;
class UInv_ItemVM;
class UInv_FragmentContainer;
class UInv_ModifierContainerVM;

/**
 * Mode for displaying item comparison.
 */
UENUM(BlueprintType)
enum class EInv_ComparisonDisplayMode : uint8
{
	/** Show comparison colors inline in the hovered item's description */
	Inline,

	/** Show two side-by-side ItemDescription widgets */
	SideBySide,

	/** No comparison display */
	None
};

/**
 * Widget that displays item details using FragmentContainers.
 * Each FragmentContainer within this widget will be populated with
 * FragmentVMs from the current ItemVM that match its ContainerTag.
 */
UCLASS()
class INVENTORY_API UInv_ItemDescription : public UUInv_Composite
{
	GENERATED_BODY()

public:
	virtual void NativeOnInitialized() override;

	FVector2D GetBoxSize() const;
	virtual void SetVisibility(ESlateVisibility InVisibility) override;

	/**
	 * Set the ItemVM to display. Updates all FragmentContainers.
	 * @param ItemVM The ItemVM to display (pass nullptr to clear)
	 */
	UFUNCTION(BlueprintCallable, Category = "Item Description")
	void SetItemVM(UInv_ItemVM* ItemVM);

	/** Get the currently displayed ItemVM */
	UFUNCTION(BlueprintPure, Category = "Item Description")
	UInv_ItemVM* GetCurrentItemVM() const { return CurrentItemVM; }

	// ============================================
	// Comparison Support
	// ============================================

	/**
	 * Set a comparison item for inline display.
	 * Updates modifier colors to show better/worse vs equipped item.
	 * @param EquippedItemVM The equipped item to compare against
	 */
	UFUNCTION(BlueprintCallable, Category = "Item Description|Comparison")
	void SetComparisonItem(UInv_ItemVM* EquippedItemVM);

	/**
	 * Clear any comparison highlighting.
	 */
	UFUNCTION(BlueprintCallable, Category = "Item Description|Comparison")
	void ClearComparison();

	/** Whether comparison highlighting is currently active */
	UFUNCTION(BlueprintPure, Category = "Item Description|Comparison")
	bool HasActiveComparison() const { return ComparisonItemVM != nullptr; }

	/** Get the comparison item (if any) */
	UFUNCTION(BlueprintPure, Category = "Item Description|Comparison")
	UInv_ItemVM* GetComparisonItemVM() const { return ComparisonItemVM; }

protected:
	/** Current ItemVM being displayed */
	UPROPERTY(BlueprintReadOnly, Category = "Item Description")
	TObjectPtr<UInv_ItemVM> CurrentItemVM;

	/** Item being compared against (for inline comparison) */
	UPROPERTY(BlueprintReadOnly, Category = "Item Description|Comparison")
	TObjectPtr<UInv_ItemVM> ComparisonItemVM;

	/** All FragmentContainers in this widget */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UInv_FragmentContainer>> FragmentContainers;

	/** Find all FragmentContainer children recursively */
	void FindFragmentContainers();

	/** Apply comparison colors to modifier VMs */
	void ApplyComparisonColors();

private:
	UPROPERTY(meta=(BindWidget))
	TObjectPtr<USizeBox> SizeBox_Root;
};