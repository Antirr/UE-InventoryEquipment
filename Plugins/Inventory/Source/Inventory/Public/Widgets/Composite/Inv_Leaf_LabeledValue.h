// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Inv_Leaf.h"
#include "Inv_Leaf_LabeledValue.generated.h"

class UTextBlock;
/**
 * 
 */
UCLASS()
class INVENTORY_API UInv_Leaf_LabeledValue : public UInv_Leaf
{
	GENERATED_BODY()

public:
	virtual void NativePreConstruct() override;
	
	void SetText_Label(const FText& Text, bool bCollapse) const;
	void SetText_Value(const FText& Text, bool bCollapse) const;

protected:
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget, AllowPrivateAccess = "true"), Category = "Inventory")
	TObjectPtr<UTextBlock> Text_Label;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget, AllowPrivateAccess = "true"), Category = "Inventory")
	TObjectPtr<UTextBlock> Text_Value;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory")
	int32 FontSize_Label {12};

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory")
	int32 FontSize_Value {18};
};
