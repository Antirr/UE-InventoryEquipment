#include "InventoryManagement/Components/Inv_PlayerInventoryComponent.h"

#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"
#include "Engine/LocalPlayer.h"

DEFINE_LOG_CATEGORY_STATIC(LogInvPlayerInventory, Log, All);

UInv_PlayerInventoryComponent::UInv_PlayerInventoryComponent()
{
}

void UInv_PlayerInventoryComponent::BeginPlay()
{
	Super::BeginPlay();

	UE_LOG(LogInvPlayerInventory, Log, TEXT("========== PlayerInventoryComponent::BeginPlay =========="));
	UE_LOG(LogInvPlayerInventory, Log, TEXT("Owner: %s"), GetOwner() ? *GetOwner()->GetName() : TEXT("NULL"));

	// Only setup input for local controllers
	if (APlayerController* PC = Cast<APlayerController>(GetOwner()))
	{
		UE_LOG(LogInvPlayerInventory, Log, TEXT("IsLocalController: %s"), PC->IsLocalController() ? TEXT("true") : TEXT("false"));
		if (PC->IsLocalController())
		{
			SetupInputBindings();
		}
	}
	else
	{
		UE_LOG(LogInvPlayerInventory, Warning, TEXT("Owner is not a PlayerController!"));
	}

	UE_LOG(LogInvPlayerInventory, Log, TEXT("========== PlayerInventoryComponent::BeginPlay Complete =========="));
}

void UInv_PlayerInventoryComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	TeardownInputBindings();
	Super::EndPlay(EndPlayReason);
}

void UInv_PlayerInventoryComponent::SetupInputBindings()
{
	UE_LOG(LogInvPlayerInventory, Log, TEXT("SetupInputBindings: Starting..."));

	APlayerController* PC = Cast<APlayerController>(GetOwner());
	if (!PC)
	{
		UE_LOG(LogInvPlayerInventory, Warning, TEXT("SetupInputBindings: No PlayerController owner"));
		return;
	}

	ULocalPlayer* LocalPlayer = PC->GetLocalPlayer();
	if (!LocalPlayer)
	{
		UE_LOG(LogInvPlayerInventory, Warning, TEXT("SetupInputBindings: No LocalPlayer"));
		return;
	}

	// Add IMC to Enhanced Input
	if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(LocalPlayer))
	{
		if (InventoryIMC)
		{
			Subsystem->AddMappingContext(InventoryIMC, 1); // Priority 1 (above default)
			UE_LOG(LogInvPlayerInventory, Log, TEXT("  Added InventoryIMC: %s"), *InventoryIMC->GetName());
		}
		else
		{
			UE_LOG(LogInvPlayerInventory, Warning, TEXT("  InventoryIMC is NULL - configure it in Blueprint"));
		}
	}

	// Bind toggle action
	if (UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(PC->InputComponent))
	{
		if (ToggleInventoryAction)
		{
			EnhancedInput->BindAction(ToggleInventoryAction, ETriggerEvent::Started, this, &UInv_PlayerInventoryComponent::ToggleInventory);
			UE_LOG(LogInvPlayerInventory, Log, TEXT("  Bound ToggleInventoryAction: %s"), *ToggleInventoryAction->GetName());
		}
		else
		{
			UE_LOG(LogInvPlayerInventory, Warning, TEXT("  ToggleInventoryAction is NULL - configure it in Blueprint"));
		}
	}
	else
	{
		UE_LOG(LogInvPlayerInventory, Warning, TEXT("  No EnhancedInputComponent found on PlayerController"));
	}

	UE_LOG(LogInvPlayerInventory, Log, TEXT("SetupInputBindings: Complete"));
}

void UInv_PlayerInventoryComponent::TeardownInputBindings()
{
	APlayerController* PC = Cast<APlayerController>(GetOwner());
	if (!PC) return;

	ULocalPlayer* LocalPlayer = PC->GetLocalPlayer();
	if (!LocalPlayer) return;

	// Remove IMC from Enhanced Input
	if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(LocalPlayer))
	{
		if (InventoryIMC)
		{
			Subsystem->RemoveMappingContext(InventoryIMC);
			UE_LOG(LogInvPlayerInventory, Log, TEXT("Removed InventoryIMC from Enhanced Input"));
		}
	}
}

void UInv_PlayerInventoryComponent::ToggleInventory()
{
	// Delegate to base class ToggleInventoryMenu
	// (which handles both legacy and CommonUI modes)
	UE_LOG(LogInvPlayerInventory, Log, TEXT("ToggleInventory called"));
	ToggleInventoryMenu();
}
