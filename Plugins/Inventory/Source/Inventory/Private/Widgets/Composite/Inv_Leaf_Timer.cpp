#include "Widgets/Composite/Inv_Leaf_Timer.h"
#include "ViewModels/Fragments/Inv_FragmentVMs.h"
#include "Components/TextBlock.h"
#include "Components/ProgressBar.h"

void UInv_Leaf_Timer::NativePreConstruct()
{
	Super::NativePreConstruct();

	// Set default progress bar appearance in designer
	if (ProgressBar)
	{
		ProgressBar->SetPercent(0.75f);
		ProgressBar->SetFillColorAndOpacity(FullColor);
	}
}

void UInv_Leaf_Timer::SetViewModel_Implementation(UInv_FragmentVM* InViewModel)
{
	TimerVM = Cast<UInv_TimerVM>(InViewModel);
	if (TimerVM)
	{
		RefreshDisplay();
	}
}

void UInv_Leaf_Timer::RefreshDisplay()
{
	if (!TimerVM) return;

	// Update label
	if (Text_Label)
	{
		if (TimerVM->Label.IsEmpty())
		{
			Text_Label->SetVisibility(ESlateVisibility::Collapsed);
		}
		else
		{
			Text_Label->SetVisibility(ESlateVisibility::Visible);
			Text_Label->SetText(TimerVM->Label);
		}
	}

	// Update time text
	if (Text_Time)
	{
		Text_Time->SetText(TimerVM->GetFormattedRemainingTime());
	}

	// Update progress bar
	if (ProgressBar)
	{
		const float DisplayProgress = bInvertProgress ? TimerVM->GetInvertedProgress() : TimerVM->Progress;
		ProgressBar->SetPercent(DisplayProgress);

		// Lerp color based on progress
		if (bLerpColors)
		{
			const FLinearColor LerpedColor = FLinearColor::LerpUsingHSV(EmptyColor, FullColor, DisplayProgress);
			ProgressBar->SetFillColorAndOpacity(LerpedColor);
		}
	}
}
