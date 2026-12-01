#include "HotbarManagement/Components/Inv_ResponsiveHotbarComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "Engine/LocalPlayer.h"

DEFINE_LOG_CATEGORY_STATIC(LogInvResponsiveHotbar, Log, All);

UInv_ResponsiveHotbarComponent::UInv_ResponsiveHotbarComponent()
{
	// Default keybindings for a 9-slot Minecraft-style hotbar
	SlotKeys = {
		EKeys::One, EKeys::Two, EKeys::Three,
		EKeys::Four, EKeys::Five, EKeys::Six,
		EKeys::Seven, EKeys::Eight, EKeys::Nine
	};
	CycleNextKey = EKeys::MouseScrollUp;
	CyclePreviousKey = EKeys::MouseScrollDown;
	UseItemKey = FKey(); // No default - often handled elsewhere

	HotbarDisplayName = NSLOCTEXT("Hotbar", "DefaultName", "Main Hotbar");
}

void UInv_ResponsiveHotbarComponent::BeginPlay()
{
	Super::BeginPlay();

	UE_LOG(LogInvResponsiveHotbar, Log, TEXT("ResponsiveHotbarComponent::BeginPlay - %s"), *HotbarDisplayName.ToString());

	// Only setup input for local controllers
	if (const APlayerController* PC = Cast<APlayerController>(GetOwner()))
	{
		if (PC->IsLocalController())
		{
			ApplyKeyBindings();
		}
	}
}

void UInv_ResponsiveHotbarComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UnbindInputActions();
	UnregisterInputMappingContext();

	Super::EndPlay(EndPlayReason);
}

// ============================================
// Runtime Rebinding
// ============================================

void UInv_ResponsiveHotbarComponent::SetSlotKey(int32 SlotIndex, FKey NewKey)
{
	if (SlotIndex >= 0 && SlotIndex < SlotKeys.Num())
	{
		SlotKeys[SlotIndex] = NewKey;
		UE_LOG(LogInvResponsiveHotbar, Log, TEXT("SetSlotKey: Slot %d = %s"), SlotIndex, *NewKey.ToString());
	}
}

void UInv_ResponsiveHotbarComponent::AddSlotKey(FKey NewKey)
{
	SlotKeys.Add(NewKey);
	UE_LOG(LogInvResponsiveHotbar, Log, TEXT("AddSlotKey: Added %s at index %d"), *NewKey.ToString(), SlotKeys.Num() - 1);
}

void UInv_ResponsiveHotbarComponent::RemoveSlotKey(int32 SlotIndex)
{
	if (SlotIndex >= 0 && SlotIndex < SlotKeys.Num())
	{
		SlotKeys.RemoveAt(SlotIndex);
		UE_LOG(LogInvResponsiveHotbar, Log, TEXT("RemoveSlotKey: Removed slot %d"), SlotIndex);
	}
}

void UInv_ResponsiveHotbarComponent::SetCycleNextKey(FKey NewKey)
{
	CycleNextKey = NewKey;
	UE_LOG(LogInvResponsiveHotbar, Log, TEXT("SetCycleNextKey: %s"), *NewKey.ToString());
}

void UInv_ResponsiveHotbarComponent::SetCyclePreviousKey(FKey NewKey)
{
	CyclePreviousKey = NewKey;
	UE_LOG(LogInvResponsiveHotbar, Log, TEXT("SetCyclePreviousKey: %s"), *NewKey.ToString());
}

void UInv_ResponsiveHotbarComponent::SetUseItemKey(FKey NewKey)
{
	UseItemKey = NewKey;
	UE_LOG(LogInvResponsiveHotbar, Log, TEXT("SetUseItemKey: %s"), *NewKey.ToString());
}

void UInv_ResponsiveHotbarComponent::ApplyKeyBindings()
{
	UE_LOG(LogInvResponsiveHotbar, Log, TEXT("ApplyKeyBindings: Rebuilding input for %s"), *HotbarDisplayName.ToString());

	// Clean up existing bindings
	UnbindInputActions();
	UnregisterInputMappingContext();

	// Build new assets
	BuildEnhancedInputAssets();

	// Register and bind
	RegisterInputMappingContext();
	BindInputActions();

	// Notify listeners
	OnKeyBindingsChanged.Broadcast();
}

FKey UInv_ResponsiveHotbarComponent::GetSlotKey(int32 SlotIndex) const
{
	if (SlotIndex >= 0 && SlotIndex < SlotKeys.Num())
	{
		return SlotKeys[SlotIndex];
	}
	return FKey();
}

// ============================================
// Internal - Enhanced Input Asset Generation
// ============================================

void UInv_ResponsiveHotbarComponent::BuildEnhancedInputAssets()
{
	// Create IMC if needed
	if (!GeneratedIMC)
	{
		GeneratedIMC = NewObject<UInputMappingContext>(this, TEXT("GeneratedHotbarIMC"));
	}

	// Clear existing mappings
	GeneratedIMC->UnmapAll();

	// Create/update slot actions
	const int32 NumSlots = SlotKeys.Num();
	GeneratedSlotActions.SetNum(NumSlots);

	for (int32 i = 0; i < NumSlots; ++i)
	{
		const FKey& SlotKey = SlotKeys[i];
		if (!SlotKey.IsValid())
		{
			continue;
		}

		// Create action if needed
		if (!GeneratedSlotActions[i])
		{
			FName ActionName = *FString::Printf(TEXT("IA_HotbarSlot_%d"), i);
			GeneratedSlotActions[i] = NewObject<UInputAction>(this, ActionName);
			GeneratedSlotActions[i]->ValueType = EInputActionValueType::Boolean;
		}

		// Map key to action
		GeneratedIMC->MapKey(GeneratedSlotActions[i], SlotKey);
	}

	// Create cycle next action
	if (CycleNextKey.IsValid())
	{
		if (!GeneratedCycleNextAction)
		{
			GeneratedCycleNextAction = NewObject<UInputAction>(this, TEXT("IA_HotbarCycleNext"));
			GeneratedCycleNextAction->ValueType = EInputActionValueType::Boolean;
		}
		GeneratedIMC->MapKey(GeneratedCycleNextAction, CycleNextKey);
	}

	// Create cycle previous action
	if (CyclePreviousKey.IsValid())
	{
		if (!GeneratedCyclePrevAction)
		{
			GeneratedCyclePrevAction = NewObject<UInputAction>(this, TEXT("IA_HotbarCyclePrev"));
			GeneratedCyclePrevAction->ValueType = EInputActionValueType::Boolean;
		}
		GeneratedIMC->MapKey(GeneratedCyclePrevAction, CyclePreviousKey);
	}

	// Create use item action
	if (UseItemKey.IsValid())
	{
		if (!GeneratedUseItemAction)
		{
			GeneratedUseItemAction = NewObject<UInputAction>(this, TEXT("IA_HotbarUseItem"));
			GeneratedUseItemAction->ValueType = EInputActionValueType::Boolean;
		}
		GeneratedIMC->MapKey(GeneratedUseItemAction, UseItemKey);
	}

	UE_LOG(LogInvResponsiveHotbar, Log, TEXT("BuildEnhancedInputAssets: Created %d slot actions, cycle=%s/%s, use=%s"),
		NumSlots,
		CycleNextKey.IsValid() ? TEXT("yes") : TEXT("no"),
		CyclePreviousKey.IsValid() ? TEXT("yes") : TEXT("no"),
		UseItemKey.IsValid() ? TEXT("yes") : TEXT("no"));
}

void UInv_ResponsiveHotbarComponent::BindInputActions()
{
	UEnhancedInputComponent* EnhancedInput = GetEnhancedInputComponent();
	if (!EnhancedInput)
	{
		UE_LOG(LogInvResponsiveHotbar, Warning, TEXT("BindInputActions: No EnhancedInputComponent found"));
		return;
	}

	BoundInputComponent = EnhancedInput;
	SlotBindingHandles.Empty();

	// Bind slot actions
	for (int32 i = 0; i < GeneratedSlotActions.Num(); ++i)
	{
		if (UInputAction* Action = GeneratedSlotActions[i])
		{
			// Capture slot index by value in lambda
			FEnhancedInputActionEventBinding& Binding = EnhancedInput->BindAction(
				Action,
				ETriggerEvent::Started,
				this,
				&UInv_ResponsiveHotbarComponent::HandleSlotSelected,
				i
			);
			SlotBindingHandles.Add(Binding.GetHandle());
		}
	}

	// Bind cycle next
	if (GeneratedCycleNextAction)
	{
		FEnhancedInputActionEventBinding& Binding = EnhancedInput->BindAction(
			GeneratedCycleNextAction,
			ETriggerEvent::Started,
			this,
			&UInv_ResponsiveHotbarComponent::HandleCycleNext
		);
		CycleNextBindingHandle = Binding.GetHandle();
	}

	// Bind cycle previous
	if (GeneratedCyclePrevAction)
	{
		FEnhancedInputActionEventBinding& Binding = EnhancedInput->BindAction(
			GeneratedCyclePrevAction,
			ETriggerEvent::Started,
			this,
			&UInv_ResponsiveHotbarComponent::HandleCyclePrevious
		);
		CyclePrevBindingHandle = Binding.GetHandle();
	}

	// Bind use item
	if (GeneratedUseItemAction)
	{
		FEnhancedInputActionEventBinding& Binding = EnhancedInput->BindAction(
			GeneratedUseItemAction,
			ETriggerEvent::Started,
			this,
			&UInv_ResponsiveHotbarComponent::HandleUseItem
		);
		UseItemBindingHandle = Binding.GetHandle();
	}

	UE_LOG(LogInvResponsiveHotbar, Log, TEXT("BindInputActions: Bound %d slot actions + cycle + use"), SlotBindingHandles.Num());
}

void UInv_ResponsiveHotbarComponent::UnbindInputActions()
{
	if (!BoundInputComponent.IsValid())
	{
		return;
	}

	UEnhancedInputComponent* EnhancedInput = BoundInputComponent.Get();

	// Remove slot bindings
	for (uint32 Handle : SlotBindingHandles)
	{
		EnhancedInput->RemoveBindingByHandle(Handle);
	}
	SlotBindingHandles.Empty();

	// Remove cycle bindings
	if (CycleNextBindingHandle != 0)
	{
		EnhancedInput->RemoveBindingByHandle(CycleNextBindingHandle);
		CycleNextBindingHandle = 0;
	}

	if (CyclePrevBindingHandle != 0)
	{
		EnhancedInput->RemoveBindingByHandle(CyclePrevBindingHandle);
		CyclePrevBindingHandle = 0;
	}

	// Remove use item binding
	if (UseItemBindingHandle != 0)
	{
		EnhancedInput->RemoveBindingByHandle(UseItemBindingHandle);
		UseItemBindingHandle = 0;
	}

	BoundInputComponent.Reset();

	UE_LOG(LogInvResponsiveHotbar, Log, TEXT("UnbindInputActions: Cleared all bindings"));
}

void UInv_ResponsiveHotbarComponent::RegisterInputMappingContext()
{
	if (!GeneratedIMC)
	{
		return;
	}

	if (UEnhancedInputLocalPlayerSubsystem* Subsystem = GetEnhancedInputSubsystem())
	{
		Subsystem->AddMappingContext(GeneratedIMC, IMCPriority);
		UE_LOG(LogInvResponsiveHotbar, Log, TEXT("RegisterInputMappingContext: Added at priority %d"), IMCPriority);
	}
}

void UInv_ResponsiveHotbarComponent::UnregisterInputMappingContext()
{
	if (!GeneratedIMC)
	{
		return;
	}

	if (UEnhancedInputLocalPlayerSubsystem* Subsystem = GetEnhancedInputSubsystem())
	{
		Subsystem->RemoveMappingContext(GeneratedIMC);
		UE_LOG(LogInvResponsiveHotbar, Log, TEXT("UnregisterInputMappingContext: Removed"));
	}
}

UEnhancedInputLocalPlayerSubsystem* UInv_ResponsiveHotbarComponent::GetEnhancedInputSubsystem() const
{
	const APlayerController* PC = Cast<APlayerController>(GetOwner());
	if (!PC)
	{
		return nullptr;
	}

	const ULocalPlayer* LocalPlayer = PC->GetLocalPlayer();
	if (!LocalPlayer)
	{
		return nullptr;
	}

	return ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(LocalPlayer);
}

UEnhancedInputComponent* UInv_ResponsiveHotbarComponent::GetEnhancedInputComponent() const
{
	const APlayerController* PC = Cast<APlayerController>(GetOwner());
	if (!PC)
	{
		return nullptr;
	}

	return Cast<UEnhancedInputComponent>(PC->InputComponent);
}

// ============================================
// Input Handlers
// ============================================

void UInv_ResponsiveHotbarComponent::HandleSlotSelected(int32 SlotIndex)
{
	if (SlotIndex >= 0 && SlotIndex < GetSlotCount())
	{
		SelectSlot(static_cast<uint8>(SlotIndex));
		UE_LOG(LogInvResponsiveHotbar, Verbose, TEXT("HandleSlotSelected: %d"), SlotIndex);
	}
}

void UInv_ResponsiveHotbarComponent::HandleCycleNext()
{
	CycleNext();
	UE_LOG(LogInvResponsiveHotbar, Verbose, TEXT("HandleCycleNext"));
}

void UInv_ResponsiveHotbarComponent::HandleCyclePrevious()
{
	CyclePrevious();
	UE_LOG(LogInvResponsiveHotbar, Verbose, TEXT("HandleCyclePrevious"));
}

void UInv_ResponsiveHotbarComponent::HandleUseItem()
{
	UseSelectedItem();
	UE_LOG(LogInvResponsiveHotbar, Verbose, TEXT("HandleUseItem"));
}
