#include "Player/Inv_PlayerController.h"

#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"
#include "Interaction/Inv_InteractionComponent.h"
#include "InventoryManagement/Components/Inv_PlayerInventoryComponent.h"
#include "UI/Inv_UIManagerSubsystem.h"
#include "Engine/LocalPlayer.h"

DEFINE_LOG_CATEGORY_STATIC(LogInvPlayerController, Log, All);

void AInv_PlayerController::BeginPlay()
{
	Super::BeginPlay();

	UE_LOG(LogInvPlayerController, Log, TEXT("========== Inv_PlayerController::BeginPlay =========="));
	UE_LOG(LogInvPlayerController, Log, TEXT("Controller: %s, IsLocalController: %s"),
		*GetName(), IsLocalController() ? TEXT("true") : TEXT("false"));

	// Find components added via Blueprint
	FindComponents();

	// Add default IMCs
	if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		UE_LOG(LogInvPlayerController, Log, TEXT("Adding %d default IMCs"), DefaultIMCs.Num());
		for (UInputMappingContext* IMC : DefaultIMCs)
		{
			if (IMC)
			{
				Subsystem->AddMappingContext(IMC, 0);
				UE_LOG(LogInvPlayerController, Log, TEXT("  Added IMC: %s"), *IMC->GetName());
			}
		}
	}

	// Create HUD widget
	CreateHUDWidget();

	UE_LOG(LogInvPlayerController, Log, TEXT("========== Inv_PlayerController::BeginPlay Complete =========="));
}

void AInv_PlayerController::FindComponents()
{
	UE_LOG(LogInvPlayerController, Log, TEXT("FindComponents: Searching for components..."));

	// Find InteractionComponent
	InteractionComponent = FindComponentByClass<UInv_InteractionComponent>();
	if (InteractionComponent.IsValid())
	{
		UE_LOG(LogInvPlayerController, Log, TEXT("  Found InteractionComponent: %s"), *InteractionComponent->GetName());
	}
	else
	{
		UE_LOG(LogInvPlayerController, Warning, TEXT("  InteractionComponent NOT FOUND - add it to your Blueprint"));
	}

	// Find PlayerInventoryComponent
	PlayerInventoryComponent = FindComponentByClass<UInv_PlayerInventoryComponent>();
	if (PlayerInventoryComponent.IsValid())
	{
		UE_LOG(LogInvPlayerController, Log, TEXT("  Found PlayerInventoryComponent: %s"), *PlayerInventoryComponent->GetName());
	}
	else
	{
		UE_LOG(LogInvPlayerController, Warning, TEXT("  PlayerInventoryComponent NOT FOUND - add it to your Blueprint"));
	}
}

void AInv_PlayerController::CreateHUDWidget()
{
	if (!IsLocalController())
	{
		UE_LOG(LogInvPlayerController, Log, TEXT("CreateHUDWidget: Skipping (not local controller)"));
		return;
	}

	// Use CommonUI UIManagerSubsystem to show HUD on Game layer
	if (ULocalPlayer* LP = GetLocalPlayer())
	{
		if (UInv_UIManagerSubsystem* UIManager = LP->GetSubsystem<UInv_UIManagerSubsystem>())
		{
			UE_LOG(LogInvPlayerController, Log, TEXT("CreateHUDWidget: Creating HUD via UIManagerSubsystem"));
			UIManager->ShowHUD();
			return;
		}
	}

	UE_LOG(LogInvPlayerController, Warning, TEXT("CreateHUDWidget: UIManagerSubsystem not available"));
}
