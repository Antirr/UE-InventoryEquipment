// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Inv_CompositeBase.h"
#include "CommonUI/Public/CommonTextBlock.h"
#include "Inv_Leaf.generated.h"

class UInv_FragmentVM;

/**
 * Base class for leaf widgets in the Composite pattern.
 * Supports ViewModel binding for MVVM architecture.
 */
UCLASS()
class INVENTORY_API UInv_Leaf : public UInv_CompositeBase
{
	GENERATED_BODY()

public:
	virtual void ApplyFunction(FuncType Function) override;

	/**
	 * Set the ViewModel for this leaf. Called by FragmentContainer.
	 * Override in Blueprint to:
	 * 1. Cast to the appropriate VM type (Inv_TextVM, Inv_ImageVM, etc.)
	 * 2. Store in a Blueprint variable
	 * 3. Widget properties are bound via View Bindings in UMG Designer
	 *
	 * @param InViewModel The fragment ViewModel to bind
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Inventory")
	void SetViewModel(UInv_FragmentVM* InViewModel);

	/**
	 * Set the CommonUI text style for this leaf. Called by FragmentContainer.
	 * Override in Blueprint to apply styling to text elements.
	 *
	 * @param InTextStyleClass The CommonUI text style class to apply
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Inventory|Style")
	void SetTextStyle(TSubclassOf<UCommonTextStyle> InTextStyleClass);

protected:
	/** The current text style class applied to this leaf */
	UPROPERTY(BlueprintReadOnly, Category = "Inventory|Style")
	TSubclassOf<UCommonTextStyle> TextStyleClass;
};