// Fill out your copyright notice in the Description page of Project Settings.


#include "Widgets/Composite/Inv_Leaf.h"
#include "ViewModels/Fragments/Inv_FragmentVM.h"

void UInv_Leaf::ApplyFunction(FuncType Function)
{
	Function(this);
}

void UInv_Leaf::SetViewModel_Implementation(UInv_FragmentVM* InViewModel)
{
	// Default C++ implementation does nothing.
	// Blueprint overrides this to store the ViewModel and set up bindings.
}

void UInv_Leaf::SetTextStyle_Implementation(TSubclassOf<UCommonTextStyle> InTextStyleClass)
{
	// Store the style class for Blueprint access
	TextStyleClass = InTextStyleClass;
	// Blueprint overrides this to apply the style to text elements.
}
