#include "Widgets/HUD/Inv_InfoMessage.h"

#include "Components/TextBlock.h"
#include "ViewModels/Inv_InteractionVM.h"

void UInv_InfoMessage::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (Text_Message)
	{
		Text_Message->SetText(FText::GetEmpty());
	}
	MessageHide();
}

void UInv_InfoMessage::SetViewModel(UInv_InteractionVM* InViewModel)
{
	InteractionVM = InViewModel;

	// Initial sync from VM
	RefreshFromViewModel();
}

void UInv_InfoMessage::RefreshFromViewModel()
{
	if (InteractionVM)
	{
		OnMessageChanged();
		OnVisibilityChanged();
	}
}

void UInv_InfoMessage::SetMessage(const FText& Message, bool bUseTimer)
{
	if (Text_Message)
	{
		Text_Message->SetText(Message);
	}

	if (!bIsMessageActive)
	{
		MessageShow();
	}
	bIsMessageActive = true;

	if (bUseTimer && GetWorld())
	{
		GetWorld()->GetTimerManager().SetTimer(MessageTimer, [this]()
		{
			MessageHide();
			bIsMessageActive = false;
		}, MessageLifeTime, false);
	}
}

void UInv_InfoMessage::OnMessageChanged()
{
	if (InteractionVM && Text_Message)
	{
		Text_Message->SetText(InteractionVM->Message);
	}
}

void UInv_InfoMessage::OnVisibilityChanged()
{
	if (!InteractionVM)
	{
		return;
	}

	const bool bShouldBeVisible = (InteractionVM->Visibility != ESlateVisibility::Collapsed);

	if (bShouldBeVisible)
	{
		if (!bIsMessageActive)
		{
			MessageShow();
			bIsMessageActive = true;
		}
	}
	else
	{
		if (bIsMessageActive)
		{
			MessageHide();
			bIsMessageActive = false;
		}
	}

	SetVisibility(InteractionVM->Visibility);
}
