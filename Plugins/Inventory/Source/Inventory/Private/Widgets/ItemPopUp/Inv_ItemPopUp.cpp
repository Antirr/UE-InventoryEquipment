#include "Widgets/ItemPopUp/Inv_ItemPopUp.h"

#include "Components/Button.h"
#include "Components/SizeBox.h"
#include "Components/Slider.h"
#include "Components/TextBlock.h"
#include "ViewModels/Inv_ItemPopUpVM.h"

void UInv_ItemPopUp::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	Button_Split->OnClicked.AddDynamic(this, &ThisClass::SplitButtonClicked);
	Button_Drop->OnClicked.AddDynamic(this, &ThisClass::DropButtonClicked);
	Button_Consume->OnClicked.AddDynamic(this, &ThisClass::ConsumeButtonClicked);
	Slider_Split->OnValueChanged.AddDynamic(this, &ThisClass::SliderValueChanged);
}

// ============================================
// CommonActivatableWidget Overrides
// ============================================

UWidget* UInv_ItemPopUp::NativeGetDesiredFocusTarget() const
{
	// Focus the drop button by default (most common action)
	if (Button_Drop && Button_Drop->GetVisibility() == ESlateVisibility::Visible)
	{
		return Button_Drop;
	}
	return nullptr;
}

void UInv_ItemPopUp::NativeOnActivated()
{
	Super::NativeOnActivated();
}

void UInv_ItemPopUp::NativeOnDeactivated()
{
	Super::NativeOnDeactivated();

	// Clean up delegates
	OnSplit.Unbind();
	OnDrop.Unbind();
	OnConsume.Unbind();

	// Notify owner for cleanup
	OnClosed.Broadcast();

	// Remove from parent (canvas panel)
	RemoveFromParent();
}

void UInv_ItemPopUp::NativeOnMouseLeave(const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseLeave(InMouseEvent);

	// Close popup when mouse leaves
	DeactivateWidget();
}

int32 UInv_ItemPopUp::GetSplitAmount() const
{
	return FMath::Floor(Slider_Split->GetValue());
}

void UInv_ItemPopUp::SplitButtonClicked()
{
	if (OnSplit.ExecuteIfBound(GetSplitAmount(), GridIndex))
	{
		DeactivateWidget();
	}
}

void UInv_ItemPopUp::DropButtonClicked()
{
	if (OnDrop.ExecuteIfBound(GridIndex))
	{
		DeactivateWidget();
	}
}

void UInv_ItemPopUp::ConsumeButtonClicked()
{
	if (OnConsume.ExecuteIfBound(GridIndex))
	{
		DeactivateWidget();
	}
}

void UInv_ItemPopUp::SliderValueChanged(float NewValue)
{
	Text_SplitAmount->SetText(FText::AsNumber(FMath::Floor(NewValue)));
}

void UInv_ItemPopUp::CollapseSplitButton() const
{
	Button_Split->SetVisibility(ESlateVisibility::Collapsed);
	Slider_Split->SetVisibility(ESlateVisibility::Collapsed);
	Text_SplitAmount->SetVisibility(ESlateVisibility::Collapsed);
}

void UInv_ItemPopUp::CollapseConsumeButton() const
{
	Button_Consume->SetVisibility(ESlateVisibility::Collapsed);
}

void UInv_ItemPopUp::SetSliderParams(const float Max, const float Value) const
{
	Slider_Split->SetMaxValue(Max);
	Slider_Split->SetMinValue(1);
	Slider_Split->SetValue(Value);
	Text_SplitAmount->SetText(FText::AsNumber(FMath::Floor(Value)));
}

FVector2D UInv_ItemPopUp::GetBoxSize() const
{
	if (SizeBox_Root)
	{
		return FVector2D(SizeBox_Root->GetWidthOverride(), SizeBox_Root->GetHeightOverride());
	}
	return FVector2D(200.f, 150.f); // Default fallback
}

// ============================================
// ViewModel Binding
// ============================================

void UInv_ItemPopUp::SetViewModel(UInv_ItemPopUpVM* InViewModel)
{
	if (InViewModel)
	{
		// Notify Blueprint for binding setup (Blueprint stores the VM, not C++)
		OnViewModelSet(InViewModel);
	}
}
