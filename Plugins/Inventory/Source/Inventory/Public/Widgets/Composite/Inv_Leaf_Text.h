// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Inv_Leaf.h"
#include "Inv_Leaf_Text.generated.h"

class UTextBlock;
/**
 * 
 */
UCLASS()
class INVENTORY_API UInv_Leaf_Text : public UInv_Leaf
{
	GENERATED_BODY()

public:
	virtual void NativePreConstruct() override;
	
	void SetText(const FText& Text) const;
	
protected:
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget, AllowPrivateAccess = "true"), Category = "Inventory")
	TObjectPtr<UTextBlock> Text_LeafText;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory")
	int32 FontSize {12};
};
