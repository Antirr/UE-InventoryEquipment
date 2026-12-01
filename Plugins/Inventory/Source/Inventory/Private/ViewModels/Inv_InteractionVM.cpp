#include "ViewModels/Inv_InteractionVM.h"
#include "Interaction/Inv_Interactable.h"

DEFINE_LOG_CATEGORY_STATIC(LogInvInteractionVM, Log, All);

void UInv_InteractionVM::SetInteractable(UObject* InInteractable)
{
	Interactable = InInteractable;

	// Update message from interactable
	FText NewMessage = FText::GetEmpty();
	if (Interactable.IsValid())
	{
		NewMessage = IInv_Interactable::Execute_GetInteractionMessage(Interactable.Get());
	}

	if (!Message.EqualTo(NewMessage))
	{
		Message = NewMessage;
		UE_LOG(LogInvInteractionVM, Log, TEXT("SetInteractable: Message changed to '%s'"), *Message.ToString());
		UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(Message);
	}

	// Update visibility based on whether we have an interactable
	const ESlateVisibility NewVisibility = Interactable.IsValid()
		? ESlateVisibility::HitTestInvisible
		: ESlateVisibility::Collapsed;

	if (Visibility != NewVisibility)
	{
		Visibility = NewVisibility;
		UE_LOG(LogInvInteractionVM, Log, TEXT("SetInteractable: Visibility changed to %s"),
			NewVisibility == ESlateVisibility::HitTestInvisible ? TEXT("HitTestInvisible") : TEXT("Collapsed"));
		UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(Visibility);
	}
}

void UInv_InteractionVM::Clear()
{
	SetInteractable(nullptr);
}
