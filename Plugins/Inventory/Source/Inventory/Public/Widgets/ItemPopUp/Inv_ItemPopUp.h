#pragma once

#include "CoreMinimal.h"
#include "CommonActivatableWidget.h"
#include "Inv_ItemPopUp.generated.h"

class UButton;
class UTextBlock;
class USlider;
class USizeBox;
class UInv_ItemPopUpVM;

DECLARE_DYNAMIC_DELEGATE_TwoParams(FOnPopUpMenuSplit, int32, SplitAmount, int32, Index);
DECLARE_DYNAMIC_DELEGATE_OneParam(FOnPopUpMenuDrop, int32, Index);
DECLARE_DYNAMIC_DELEGATE_OneParam(FOnPopUpMenuConsume, int32, Index);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnPopUpClosed);

/**
 * Context menu popup for inventory items.
 * Inherits from UCommonActivatableWidget for proper focus behavior.
 * Should be added to a CanvasPanel and positioned via canvas slot.
 */
UCLASS()
class INVENTORY_API UInv_ItemPopUp : public UCommonActivatableWidget
{
	GENERATED_BODY()

public:
	virtual void NativeOnInitialized() override;

	// ============================================
	// CommonActivatableWidget Overrides
	// ============================================

	virtual UWidget* NativeGetDesiredFocusTarget() const override;

protected:
	virtual void NativeOnActivated() override;
	virtual void NativeOnDeactivated() override;
	virtual void NativeOnMouseLeave(const FPointerEvent& InMouseEvent) override;

public:
	FOnPopUpMenuSplit OnSplit;
	FOnPopUpMenuDrop OnDrop;
	FOnPopUpMenuConsume OnConsume;

	/** Called when the popup is closed (for cleanup) */
	FOnPopUpClosed OnClosed;

	int32 GetSplitAmount() const;

	void CollapseSplitButton() const;
	void CollapseConsumeButton() const;
	void SetSliderParams(const float Max, const float Value) const;

	FVector2D GetBoxSize() const;
	void SetGridIndex(int32 Index) { GridIndex = Index; }
	int32 GetGridIndex() const { return GridIndex; }

	// ============================================
	// ViewModel Binding
	// ============================================

	/**
	 * Set the ViewModel for this popup.
	 * Called by the parent widget to establish the binding.
	 * The ViewModel is stored in Blueprint, not C++.
	 */
	UFUNCTION(BlueprintCallable, Category = "ItemPopUp")
	void SetViewModel(UInv_ItemPopUpVM* InViewModel);

	/** Called when an ItemPopUpViewModel is assigned. Override in Blueprint to set up bindings. */
	UFUNCTION(BlueprintImplementableEvent, Category = "ItemPopUp")
	void OnViewModelSet(UInv_ItemPopUpVM* InViewModel);

protected:
	/** The popup content - this should be the root widget in Blueprint */
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget), Category = "ItemPopUp|Widgets")
	TObjectPtr<USizeBox> SizeBox_Root;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget), Category = "ItemPopUp|Widgets")
	TObjectPtr<UButton> Button_Split;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget), Category = "ItemPopUp|Widgets")
	TObjectPtr<UButton> Button_Drop;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget), Category = "ItemPopUp|Widgets")
	TObjectPtr<UButton> Button_Consume;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget), Category = "ItemPopUp|Widgets")
	TObjectPtr<USlider> Slider_Split;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget), Category = "ItemPopUp|Widgets")
	TObjectPtr<UTextBlock> Text_SplitAmount;

private:
	int32 GridIndex {INDEX_NONE};

	UFUNCTION()
	void SplitButtonClicked();

	UFUNCTION()
	void DropButtonClicked();

	UFUNCTION()
	void ConsumeButtonClicked();

	UFUNCTION()
	void SliderValueChanged(float NewValue);
};
