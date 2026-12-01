#include "Widgets/Inventory/InventoryBase/Inv_InventoryBase.h"
#include "ViewModels/Inv_InventoryVM.h"
#include "CommonInputBaseTypes.h"
#include "Input/CommonUIInputTypes.h"
#include "InputAction.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Player/Inv_PlayerController.h"
#include "InventoryManagement/Components/Inv_PlayerInventoryComponent.h"

DEFINE_LOG_CATEGORY_STATIC(LogInvInventoryBase, Log, All);

void UInv_InventoryBase::SetInventoryViewModel(UInv_InventoryVM* InViewModel)
{
	UE_LOG(LogInvInventoryBase, Warning, TEXT("SetInventoryViewModel called - VM: %s"),
		InViewModel ? TEXT("Valid") : TEXT("NULL"));

	InventoryViewModel = InViewModel;

	// Call Blueprint event so widgets can wire up their children
	if (InViewModel)
	{
		UE_LOG(LogInvInventoryBase, Warning, TEXT("  Calling OnInventoryViewModelSet Blueprint event"));
		OnInventoryViewModelSet(InViewModel);
	}
}

void UInv_InventoryBase::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	// Make sure this widget can receive key input
	SetIsFocusable(true);
}

void UInv_InventoryBase::NativeOnActivated()
{
	Super::NativeOnActivated();

	UE_LOG(LogInvInventoryBase, Log, TEXT("NativeOnActivated: %s"), *GetName());

	// Sync CloseKeys with the PlayerController's ToggleInventoryAction keys
	if (APlayerController* PC = GetOwningPlayer())
	{
		SyncCloseKeysFromPlayerController(PC);
	}

	// Input mode is handled by CommonUI via GetDesiredInputConfig()
}

void UInv_InventoryBase::NativeOnDeactivated()
{
	UE_LOG(LogInvInventoryBase, Log, TEXT("NativeOnDeactivated: %s"), *GetName());

	// CommonUI handles restoring previous input mode
	Super::NativeOnDeactivated();
}

UWidget* UInv_InventoryBase::NativeGetDesiredFocusTarget() const
{
	// Subclasses should override this to return the first focusable element
	return nullptr;
}

bool UInv_InventoryBase::NativeOnHandleBackAction()
{
	UE_LOG(LogInvInventoryBase, Log, TEXT("NativeOnHandleBackAction called on %s"), *GetName());
	HandleBackAction();
	return true; // We handled it
}

void UInv_InventoryBase::HandleBackAction()
{
	UE_LOG(LogInvInventoryBase, Log, TEXT("HandleBackAction: Deactivating %s"), *GetName());

	// Notify component BEFORE deactivating so it can update its state
	OnInventoryClosed.Broadcast();

	// Deactivate removes from layer stack but preserves widget instance
	// UIManager can re-add via AddWidgetInstance when opening again
	DeactivateWidget();
}

void UInv_InventoryBase::HandleCloseAction()
{
	UE_LOG(LogInvInventoryBase, Log, TEXT("HandleCloseAction: Deactivating %s"), *GetName());

	// Notify component BEFORE deactivating so it can update its state
	OnInventoryClosed.Broadcast();

	// Deactivate removes from layer stack but preserves widget instance
	DeactivateWidget();
}

FReply UInv_InventoryBase::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	const FKey Key = InKeyEvent.GetKey();

	// Check for close keys
	for (const FKey& CloseKey : CloseKeys)
	{
		if (Key == CloseKey)
		{
			UE_LOG(LogInvInventoryBase, Log, TEXT("NativeOnKeyDown: Close key pressed (%s)"), *Key.ToString());
			HandleCloseAction();
			return FReply::Handled();
		}
	}

	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

void UInv_InventoryBase::SyncCloseKeysFromPlayerController(APlayerController* PC)
{
	if (!PC) return;

	// Try to get the ToggleInventoryAction from PlayerInventoryComponent
	if (AInv_PlayerController* InvPC = Cast<AInv_PlayerController>(PC))
	{
		if (UInv_PlayerInventoryComponent* InvComp = InvPC->GetPlayerInventoryComponent())
		{
			if (UInputAction* ToggleAction = InvComp->GetToggleInventoryAction())
			{
				// Query the Enhanced Input system for keys mapped to this action
				if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
				{
					TArray<FKey> MappedKeys = Subsystem->QueryKeysMappedToAction(ToggleAction);
					if (MappedKeys.Num() > 0)
					{
						CloseKeys = MappedKeys;
						UE_LOG(LogInvInventoryBase, Log, TEXT("SyncCloseKeysFromPlayerController: Synced %d keys from ToggleInventoryAction"), CloseKeys.Num());
						for (const FKey& Key : CloseKeys)
						{
							UE_LOG(LogInvInventoryBase, Log, TEXT("  - %s"), *Key.ToString());
						}
						return;
					}
				}
			}
		}
	}

	// Fallback: if no keys found and CloseKeys is empty, use default "I" key
	if (CloseKeys.Num() == 0)
	{
		CloseKeys.Add(EKeys::I);
		UE_LOG(LogInvInventoryBase, Log, TEXT("SyncCloseKeysFromPlayerController: Using default close key (I)"));
	}
}

TOptional<FUIInputConfig> UInv_InventoryBase::GetDesiredInputConfig() const
{
	// When this widget is activated, use Menu mode for UI interaction
	// CommonUI will restore the previous input mode when deactivated
	return FUIInputConfig(ECommonInputMode::Menu, EMouseCaptureMode::NoCapture);
}
