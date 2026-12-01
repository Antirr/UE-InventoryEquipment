#include "Interaction/Inv_InteractionComponent.h"

#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"
#include "Interaction/Inv_Interactable.h"
#include "Interaction/Inv_Highlightable.h"
#include "ViewModels/Inv_InteractionVM.h"
#include "UI/Inv_UIManagerSubsystem.h"
#include "Widgets/Inv_HUDWidget.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/LocalPlayer.h"
#include "DrawDebugHelpers.h"

DEFINE_LOG_CATEGORY_STATIC(LogInvInteraction, Log, All);

UInv_InteractionComponent::UInv_InteractionComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	// Only tick in game worlds, not in editor
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

void UInv_InteractionComponent::BeginPlay()
{
	Super::BeginPlay();

	UE_LOG(LogInvInteraction, Warning, TEXT("InteractionComponent BeginPlay - Owner: %s"),
		GetOwner() ? *GetOwner()->GetName() : TEXT("NULL"));

	APlayerController* PC = GetPlayerController();
	UE_LOG(LogInvInteraction, Warning, TEXT("  PlayerController: %s, IsLocal: %s"),
		PC ? *PC->GetName() : TEXT("NULL"),
		PC ? (PC->IsLocalController() ? TEXT("YES") : TEXT("NO")) : TEXT("N/A"));

	if (PC && PC->IsLocalController())
	{
		// Enable ticking only in game for local player
		SetComponentTickEnabled(true);
		SetupInputBindings();
		CreateInteractionVM();
		UE_LOG(LogInvInteraction, Warning, TEXT("  SUCCESS - tick enabled, VM created"));
	}
	else
	{
		UE_LOG(LogInvInteraction, Error, TEXT("  FAILED - tick NOT enabled (no local PC)"));
	}
}

void UInv_InteractionComponent::CreateInteractionVM()
{
	if (!InteractionVM)
	{
		InteractionVM = NewObject<UInv_InteractionVM>(this);
		UE_LOG(LogInvInteraction, Log, TEXT("Created InteractionVM"));
	}
}

void UInv_InteractionComponent::WireUpToHUDWidget()
{
	// Already wired up
	if (bHUDWiredUp && CachedHUDWidget.IsValid())
	{
		return;
	}

	APlayerController* PC = GetPlayerController();
	if (!PC)
	{
		return;
	}

	// Get UIManagerSubsystem to find the HUD widget
	if (ULocalPlayer* LocalPlayer = PC->GetLocalPlayer())
	{
		if (UInv_UIManagerSubsystem* UIManager = LocalPlayer->GetSubsystem<UInv_UIManagerSubsystem>())
		{
			UInv_HUDWidget* HUDWidget = UIManager->GetHUDWidget();
			if (HUDWidget)
			{
				CachedHUDWidget = HUDWidget;
				HUDWidget->SetInteractionViewModel(InteractionVM);
				bHUDWiredUp = true;
				UE_LOG(LogInvInteraction, Log, TEXT("Passed InteractionVM to HUDWidget"));
			}
		}
	}
}

void UInv_InteractionComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	TeardownInputBindings();
	Super::EndPlay(EndPlayReason);
}

void UInv_InteractionComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// Safety: don't run game logic in editor
	if (!GetWorld() || !GetWorld()->IsGameWorld())
	{
		return;
	}

	// One-time log to confirm ticking is working
	static bool bLoggedTickOnce = false;
	if (!bLoggedTickOnce)
	{
		UE_LOG(LogInvInteraction, Warning, TEXT("InteractionComponent TICK is running"));
		bLoggedTickOnce = true;
	}

	// Try to wire up to HUD if not done yet (HUD is created after our BeginPlay)
	if (!bHUDWiredUp)
	{
		WireUpToHUDWidget();
	}

	TraceForInteractable();
}

void UInv_InteractionComponent::TraceForInteractable()
{
	// One-time log to confirm trace setup
	static bool bLoggedTraceOnce = false;
	if (!bLoggedTraceOnce)
	{
		UE_LOG(LogInvInteraction, Warning, TEXT("TraceForInteractable running - Channel: %d, Length: %.0f"),
			static_cast<int32>(TraceChannel.GetValue()), TraceLength);
		bLoggedTraceOnce = true;
	}

	APlayerController* PC = GetPlayerController();
	if (!PC)
	{
		if (bDebugTrace)
		{
			UE_LOG(LogInvInteraction, Warning, TEXT("TraceForInteractable: No PlayerController"));
		}
		return;
	}

	if (!GEngine || !GEngine->GameViewport)
	{
		if (bDebugTrace)
		{
			UE_LOG(LogInvInteraction, Warning, TEXT("TraceForInteractable: No GameViewport"));
		}
		return;
	}

	FVector2D ViewportSize;
	GEngine->GameViewport->GetViewportSize(ViewportSize);
	const FVector2D ViewportCenter = ViewportSize * 0.5f;

	FVector TraceStart;
	FVector Forward;
	if (!UGameplayStatics::DeprojectScreenToWorld(PC, ViewportCenter, TraceStart, Forward))
	{
		if (bDebugTrace)
		{
			UE_LOG(LogInvInteraction, Warning, TEXT("TraceForInteractable: DeprojectScreenToWorld failed"));
		}
		return;
	}

	const FVector TraceEnd = TraceStart + Forward * TraceLength;
	FHitResult HitResult;
	GetWorld()->LineTraceSingleByChannel(HitResult, TraceStart, TraceEnd, TraceChannel);

	// Always draw debug line for now to diagnose
	const FColor TraceColor = HitResult.bBlockingHit ? FColor::Green : FColor::Red;
	DrawDebugLine(GetWorld(), TraceStart, TraceEnd, TraceColor, false, -1.f, 0, 2.f);

	if (HitResult.bBlockingHit)
	{
		DrawDebugSphere(GetWorld(), HitResult.ImpactPoint, 5.f, 8, FColor::Yellow, false, -1.f, 0, 2.f);
		UE_LOG(LogInvInteraction, Warning, TEXT("Trace HIT: %s"),
			HitResult.GetActor() ? *HitResult.GetActor()->GetName() : TEXT("NULL Actor"));
	}

	LastTarget = CurrentTarget;
	CurrentTarget = HitResult.GetActor();

	// Target changed
	if (CurrentTarget != LastTarget)
	{
		if (bDebugTrace)
		{
			UE_LOG(LogInvInteraction, Log, TEXT("Target changed: %s -> %s"),
				LastTarget.IsValid() ? *LastTarget->GetName() : TEXT("None"),
				CurrentTarget.IsValid() ? *CurrentTarget->GetName() : TEXT("None"));
		}
		UpdateHighlight(CurrentTarget.Get(), LastTarget.Get());
		UpdateHUDMessage();
		OnInteractableChanged.Broadcast(CurrentTarget.Get());
	}
}

void UInv_InteractionComponent::UpdateHighlight(AActor* NewTarget, AActor* OldTarget)
{
	// Unhighlight old target
	if (OldTarget)
	{
		if (UActorComponent* Highlightable = OldTarget->FindComponentByInterface(UInv_Highlightable::StaticClass()))
		{
			IInv_Highlightable::Execute_UnHighlight(Highlightable);
		}
	}

	// Highlight new target
	if (NewTarget)
	{
		if (UActorComponent* Highlightable = NewTarget->FindComponentByInterface(UInv_Highlightable::StaticClass()))
		{
			IInv_Highlightable::Execute_Highlight(Highlightable);
		}
	}
}

void UInv_InteractionComponent::UpdateHUDMessage()
{
	if (!InteractionVM)
	{
		return;
	}

	if (!CurrentTarget.IsValid())
	{
		InteractionVM->Clear();
		return;
	}

	// Check for IInteractable interface on actor or component
	UObject* InteractableObject = nullptr;

	if (CurrentTarget->Implements<UInv_Interactable>())
	{
		InteractableObject = CurrentTarget.Get();
	}
	else if (UActorComponent* InteractableComp = CurrentTarget->FindComponentByInterface(UInv_Interactable::StaticClass()))
	{
		InteractableObject = InteractableComp;
	}

	if (InteractableObject)
	{
		// Update ViewModel - it extracts message from interactable and updates its properties
		// Blueprint MVVM bindings will automatically update the widget
		InteractionVM->SetInteractable(InteractableObject);
	}
	else
	{
		InteractionVM->Clear();
	}
}

void UInv_InteractionComponent::Interact()
{
	UE_LOG(LogInvInteraction, Warning, TEXT("Interact() called - CurrentTarget: %s"),
		CurrentTarget.IsValid() ? *CurrentTarget->GetName() : TEXT("NONE"));

	if (!CurrentTarget.IsValid())
	{
		UE_LOG(LogInvInteraction, Warning, TEXT("  No target to interact with"));
		return;
	}

	APlayerController* PC = GetPlayerController();
	if (!PC) return;

	// Check for IInteractable on actor first
	IInv_Interactable* Interactable = Cast<IInv_Interactable>(CurrentTarget.Get());
	UE_LOG(LogInvInteraction, Warning, TEXT("  Actor implements IInteractable: %s"),
		Interactable ? TEXT("YES") : TEXT("NO"));

	// If actor doesn't implement it, check components
	if (!Interactable)
	{
		if (UActorComponent* InteractableComp = CurrentTarget->FindComponentByInterface(UInv_Interactable::StaticClass()))
		{
			Interactable = Cast<IInv_Interactable>(InteractableComp);
			UE_LOG(LogInvInteraction, Warning, TEXT("  Found IInteractable on component: %s"),
				InteractableComp ? *InteractableComp->GetName() : TEXT("NULL"));
		}
	}

	if (Interactable)
	{
		bool bCanInteract = IInv_Interactable::Execute_CanInteract(Cast<UObject>(Interactable), PC);
		UE_LOG(LogInvInteraction, Warning, TEXT("  CanInteract: %s"), bCanInteract ? TEXT("YES") : TEXT("NO"));

		if (bCanInteract)
		{
			UE_LOG(LogInvInteraction, Warning, TEXT("  EXECUTING Interact on %s"), *CurrentTarget->GetName());
			IInv_Interactable::Execute_Interact(Cast<UObject>(Interactable), PC);
		}
	}
	else
	{
		UE_LOG(LogInvInteraction, Warning, TEXT("  No IInteractable found on target or components"));
	}
}

void UInv_InteractionComponent::SetupInputBindings()
{
	APlayerController* PC = GetPlayerController();
	if (!PC) return;

	ULocalPlayer* LocalPlayer = PC->GetLocalPlayer();
	if (!LocalPlayer) return;

	// Add IMC
	if (InteractionIMC)
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(LocalPlayer))
		{
			Subsystem->AddMappingContext(InteractionIMC, 0);
			UE_LOG(LogInvInteraction, Log, TEXT("Added InteractionIMC to Enhanced Input"));
		}
	}

	// Bind action
	if (InteractAction && PC->InputComponent)
	{
		if (UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(PC->InputComponent))
		{
			EnhancedInput->BindAction(InteractAction, ETriggerEvent::Started, this, &UInv_InteractionComponent::Interact);
			UE_LOG(LogInvInteraction, Log, TEXT("Bound InteractAction"));
		}
	}
}

void UInv_InteractionComponent::TeardownInputBindings()
{
	APlayerController* PC = GetPlayerController();
	if (!PC) return;

	ULocalPlayer* LocalPlayer = PC->GetLocalPlayer();
	if (!LocalPlayer) return;

	if (InteractionIMC)
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(LocalPlayer))
		{
			Subsystem->RemoveMappingContext(InteractionIMC);
			UE_LOG(LogInvInteraction, Log, TEXT("Removed InteractionIMC from Enhanced Input"));
		}
	}
}

APlayerController* UInv_InteractionComponent::GetPlayerController() const
{
	return Cast<APlayerController>(GetOwner());
}
