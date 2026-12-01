#pragma once

#include "CoreMinimal.h"
#include "Inv_Leaf.h"
#include "Inv_Leaf_AbilityGrant.generated.h"

class UImage;
class UTextBlock;
class USizeBox;

/**
 * Leaf widget for displaying ability grant information.
 * Shows icon, name, description, and level from UInv_AbilityGrantVM.
 *
 * Blueprint widget should have this layout:
 * [Horizontal Box]
 *   +-- [SizeBox: SizeBox_Icon]
 *   |     +-- [Image: Image_Icon]
 *   +-- [Vertical Box]
 *         +-- [Horizontal Box]
 *         |     +-- [TextBlock: Text_AbilityName]
 *         |     +-- [TextBlock: Text_AbilityLevel]
 *         +-- [TextBlock: Text_AbilityDescription]
 */
UCLASS()
class INVENTORY_API UInv_Leaf_AbilityGrant : public UInv_Leaf
{
	GENERATED_BODY()

public:
	virtual void SetViewModel_Implementation(UInv_FragmentVM* InViewModel) override;

protected:
	// === Bound Widgets ===

	/** Icon image for the ability */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget), Category = "Ability")
	TObjectPtr<UImage> Image_Icon;

	/** Size box wrapping the icon for consistent sizing */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget), Category = "Ability")
	TObjectPtr<USizeBox> SizeBox_Icon;

	/** Ability name text */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget), Category = "Ability")
	TObjectPtr<UTextBlock> Text_AbilityName;

	/** Ability level text (hidden if level <= 1) */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget, OptionalWidget), Category = "Ability")
	TObjectPtr<UTextBlock> Text_AbilityLevel;

	/** Ability description text */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget, OptionalWidget), Category = "Ability")
	TObjectPtr<UTextBlock> Text_AbilityDescription;

	// === Configuration ===

	/** Default icon size */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ability|Style")
	FVector2D IconSize = FVector2D(48.f, 48.f);
};
