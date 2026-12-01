#include "UI/Inv_UIManagerSubsystem.h"
#include "UI/Inv_PrimaryGameLayout.h"
#include "UI/Inv_UITags.h"
#include "Settings/Inv_DeveloperSettings.h"
#include "Widgets/Inv_HUDWidget.h"
#include "Widgets/Inventory/InventoryBase/Inv_InventoryBase.h"
#include "ViewModels/Inv_SelectionVM.h"
#include "CommonActivatableWidget.h"
#include "Widgets/CommonActivatableWidgetContainer.h"
#include "GameFramework/PlayerController.h"
#include "Engine/LocalPlayer.h"
#include "Blueprint/UserWidget.h"

DEFINE_LOG_CATEGORY_STATIC(LogInvUIManager, Log, All);

void UInv_UIManagerSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	UE_LOG(LogInvUIManager, Log, TEXT("UIManagerSubsystem Initializing..."));

	// Load classes from DeveloperSettings if not already set
	LoadClassesFromSettings();

	UE_LOG(LogInvUIManager, Log, TEXT("UIManagerSubsystem Initialized - PrimaryGameLayoutClass: %s"),
		PrimaryGameLayoutClass ? *PrimaryGameLayoutClass->GetName() : TEXT("NULL"));
}

void UInv_UIManagerSubsystem::LoadClassesFromSettings()
{
	const UInv_DeveloperSettings* Settings = UInv_DeveloperSettings::Get();
	if (!Settings)
	{
		return;
	}

	// Load PrimaryGameLayoutClass if not set
	if (!PrimaryGameLayoutClass && !Settings->PrimaryGameLayoutClass.IsNull())
	{
		PrimaryGameLayoutClass = Settings->PrimaryGameLayoutClass.LoadSynchronous();
		if (!PrimaryGameLayoutClass)
		{
			UE_LOG(LogTemp, Warning, TEXT("UInv_UIManagerSubsystem: Failed to load PrimaryGameLayoutClass from settings"));
		}
	}

	// Load HUDWidgetClass if not set
	if (!HUDWidgetClass && !Settings->HUDWidgetClass.IsNull())
	{
		HUDWidgetClass = Settings->HUDWidgetClass.LoadSynchronous();
		if (!HUDWidgetClass)
		{
			UE_LOG(LogTemp, Warning, TEXT("UInv_UIManagerSubsystem: Failed to load HUDWidgetClass from settings"));
		}
	}
}

void UInv_UIManagerSubsystem::Deinitialize()
{
	if (PrimaryGameLayout)
	{
		PrimaryGameLayout->RemoveFromParent();
		PrimaryGameLayout = nullptr;
	}

	Super::Deinitialize();
}

APlayerController* UInv_UIManagerSubsystem::GetPlayerController() const
{
	if (const ULocalPlayer* LocalPlayer = GetLocalPlayer())
	{
		return LocalPlayer->GetPlayerController(GetWorld());
	}
	return nullptr;
}

UInv_PrimaryGameLayout* UInv_UIManagerSubsystem::GetPrimaryGameLayout() const
{
	return PrimaryGameLayout;
}

void UInv_UIManagerSubsystem::CreatePrimaryGameLayout()
{
	if (PrimaryGameLayout)
	{
		// Already created
		return;
	}

	if (!PrimaryGameLayoutClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("UInv_UIManagerSubsystem: No PrimaryGameLayoutClass set"));
		return;
	}

	APlayerController* PC = GetPlayerController();
	if (!PC)
	{
		UE_LOG(LogTemp, Warning, TEXT("UInv_UIManagerSubsystem: No PlayerController found"));
		return;
	}

	PrimaryGameLayout = CreateWidget<UInv_PrimaryGameLayout>(PC, PrimaryGameLayoutClass);
	if (PrimaryGameLayout)
	{
		PrimaryGameLayout->AddToViewport(0); // Base layer
	}
}

UCommonActivatableWidget* UInv_UIManagerSubsystem::PushWidgetToLayer(FGameplayTag LayerTag, TSubclassOf<UCommonActivatableWidget> WidgetClass, bool bPersistent)
{
	if (!WidgetClass)
	{
		UE_LOG(LogInvUIManager, Warning, TEXT("PushWidgetToLayer: WidgetClass is null"));
		return nullptr;
	}

	// Ensure PrimaryGameLayout exists
	if (!PrimaryGameLayout)
	{
		CreatePrimaryGameLayout();
	}

	if (!PrimaryGameLayout)
	{
		UE_LOG(LogInvUIManager, Error, TEXT("PushWidgetToLayer: No PrimaryGameLayout"));
		return nullptr;
	}

	// For persistent widgets on non-stack layers (like HUD), check if we already have one
	// Note: CommonUI stacks don't support re-adding deactivated widgets, so bPersistent
	// only works for widgets that don't use stack-based push/pop (like always-visible HUD)
	if (bPersistent)
	{
		if (FPersistentWidgetInfo* ExistingInfo = PersistentWidgets.Find(WidgetClass))
		{
			if (IsValid(ExistingInfo->Widget))
			{
				// For persistent widgets, just activate (works if widget is still in tree)
				ExistingInfo->Widget->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
				ExistingInfo->Widget->ActivateWidget();
				UE_LOG(LogInvUIManager, Log, TEXT("PushWidgetToLayer: Activated persistent %s"),
					*WidgetClass->GetName());
				return ExistingInfo->Widget;
			}
		}
	}

	// Create new widget on the layer stack
	UCommonActivatableWidget* NewWidget = PrimaryGameLayout->PushWidgetToLayer(LayerTag, WidgetClass);

	// Track persistent widgets with their layer
	if (bPersistent && NewWidget)
	{
		FPersistentWidgetInfo Info;
		Info.Widget = NewWidget;
		Info.LayerTag = LayerTag;
		PersistentWidgets.Add(WidgetClass, Info);
		UE_LOG(LogInvUIManager, Log, TEXT("PushWidgetToLayer: Created persistent %s on layer %s"),
			*WidgetClass->GetName(), *LayerTag.ToString());
	}

	return NewWidget;
}

void UInv_UIManagerSubsystem::PopWidgetFromLayer(UCommonActivatableWidget* Widget, bool bDestroy)
{
	if (!IsValid(Widget))
	{
		return;
	}

	if (bDestroy)
	{
		// Remove from persistent tracking if present
		for (auto It = PersistentWidgets.CreateIterator(); It; ++It)
		{
			if (It->Value.Widget == Widget)
			{
				It.RemoveCurrent();
				break;
			}
		}

		Widget->DeactivateWidget();
		Widget->RemoveFromParent();
		UE_LOG(LogInvUIManager, Log, TEXT("PopWidget: Destroyed %s"), *Widget->GetName());
	}
	else
	{
		// Just deactivate (CommonUI will handle removing from stack)
		Widget->DeactivateWidget();
		UE_LOG(LogInvUIManager, Log, TEXT("PopWidget: Deactivated %s"), *Widget->GetName());
	}
}

UCommonActivatableWidget* UInv_UIManagerSubsystem::ShowModal(TSubclassOf<UCommonActivatableWidget> ModalClass)
{
	// Use Menu layer for popups (they appear above the inventory on Overlay)
	// Modals are transient - always create new
	UCommonActivatableWidget* Widget = PushWidgetToLayer(InvUITags::Layer_Menu, ModalClass, /*bPersistent=*/false);
	if (Widget)
	{
		ActiveModalWidget = Widget;
	}
	return Widget;
}

void UInv_UIManagerSubsystem::HideActiveModal()
{
	if (ActiveModalWidget.IsValid())
	{
		PopWidgetFromLayer(ActiveModalWidget.Get(), /*bDestroy=*/true);
		ActiveModalWidget.Reset();
	}
}

UCommonActivatableWidget* UInv_UIManagerSubsystem::PushOverlayWidget(TSubclassOf<UCommonActivatableWidget> WidgetClass)
{
	UCommonActivatableWidget* Widget = PushWidgetToLayer(InvUITags::Layer_Overlay, WidgetClass);
	if (Widget)
	{
		ActiveOverlayWidget = Widget;
	}
	return Widget;
}

void UInv_UIManagerSubsystem::PopOverlayWidget()
{
	if (ActiveOverlayWidget.IsValid())
	{
		ActiveOverlayWidget->DeactivateWidget();
		ActiveOverlayWidget.Reset();
	}
}

void UInv_UIManagerSubsystem::ShowHUD()
{
	UE_LOG(LogInvUIManager, Log, TEXT("ShowHUD called"));

	if (!HUDWidgetClass)
	{
		UE_LOG(LogInvUIManager, Warning, TEXT("ShowHUD: No HUDWidgetClass set - configure in Project Settings > Game > Inventory Settings"));
		return;
	}

	// Check if already created
	if (ActiveHUDWidget.IsValid())
	{
		UE_LOG(LogInvUIManager, Log, TEXT("ShowHUD: HUD already created, skipping"));
		return;
	}

	// Push HUD to Game layer - it's persistent (bPersistent=true)
	// HUD widget must override GetDesiredInputConfig() to return Game mode
	UCommonActivatableWidget* Widget = PushWidgetToLayer(InvUITags::Layer_Game, HUDWidgetClass, /*bPersistent=*/true);
	if (Widget)
	{
		ActiveHUDWidget = Widget;
		UE_LOG(LogInvUIManager, Log, TEXT("ShowHUD: SUCCESS - HUD widget pushed to Game layer: %s"), *Widget->GetName());
	}
	else
	{
		UE_LOG(LogInvUIManager, Error, TEXT("ShowHUD: FAILED to create HUD widget"));
	}
}

UInv_HUDWidget* UInv_UIManagerSubsystem::GetHUDWidget() const
{
	return Cast<UInv_HUDWidget>(ActiveHUDWidget.Get());
}

// ============================================
// Persistent Widget Management
// ============================================

UCommonActivatableWidget* UInv_UIManagerSubsystem::GetPersistentWidget(TSubclassOf<UCommonActivatableWidget> WidgetClass) const
{
	if (!WidgetClass)
	{
		return nullptr;
	}

	if (const FPersistentWidgetInfo* Info = PersistentWidgets.Find(WidgetClass))
	{
		return Info->Widget;
	}
	return nullptr;
}

UCommonActivatableWidget* UInv_UIManagerSubsystem::ShowPersistentWidget(
	TSubclassOf<UCommonActivatableWidget> WidgetClass,
	FGameplayTag LayerTag)
{
	if (!WidgetClass)
	{
		UE_LOG(LogInvUIManager, Warning, TEXT("ShowPersistentWidget: WidgetClass is null"));
		return nullptr;
	}

	// Ensure PrimaryGameLayout exists
	if (!PrimaryGameLayout)
	{
		CreatePrimaryGameLayout();
	}

	if (!PrimaryGameLayout)
	{
		UE_LOG(LogInvUIManager, Error, TEXT("ShowPersistentWidget: No PrimaryGameLayout"));
		return nullptr;
	}

	// Check if widget already exists
	if (FPersistentWidgetInfo* ExistingInfo = PersistentWidgets.Find(WidgetClass))
	{
		if (IsValid(ExistingInfo->Widget))
		{
			// Widget instance exists - check if already active in stack
			if (ExistingInfo->Widget->IsActivated())
			{
				UE_LOG(LogInvUIManager, Log, TEXT("ShowPersistentWidget: %s already active"),
					*WidgetClass->GetName());
				return ExistingInfo->Widget;
			}

			// Widget was deactivated - re-add to layer stack via AddWidgetInstance
			if (PrimaryGameLayout->AddWidgetInstanceToLayer(ExistingInfo->LayerTag, ExistingInfo->Widget))
			{
				UE_LOG(LogInvUIManager, Log, TEXT("ShowPersistentWidget: Re-added %s to layer %s"),
					*WidgetClass->GetName(), *ExistingInfo->LayerTag.ToString());
				return ExistingInfo->Widget;
			}
			else
			{
				UE_LOG(LogInvUIManager, Warning, TEXT("ShowPersistentWidget: Failed to re-add %s, will recreate"),
					*WidgetClass->GetName());
				// Fall through to create new
			}
		}
		// Widget was garbage collected or re-add failed, remove stale entry
		PersistentWidgets.Remove(WidgetClass);
	}

	// Widget doesn't exist, create new via PushWidgetToLayer
	UCommonActivatableWidget* NewWidget = PrimaryGameLayout->PushWidgetToLayer(LayerTag, WidgetClass);
	if (NewWidget)
	{
		// Track as persistent widget
		FPersistentWidgetInfo Info;
		Info.Widget = NewWidget;
		Info.LayerTag = LayerTag;
		PersistentWidgets.Add(WidgetClass, Info);

		UE_LOG(LogInvUIManager, Log, TEXT("ShowPersistentWidget: Created new %s on layer %s"),
			*WidgetClass->GetName(), *LayerTag.ToString());
	}
	return NewWidget;
}

void UInv_UIManagerSubsystem::HidePersistentWidget(TSubclassOf<UCommonActivatableWidget> WidgetClass)
{
	if (!WidgetClass)
	{
		return;
	}

	if (FPersistentWidgetInfo* Info = PersistentWidgets.Find(WidgetClass))
	{
		if (IsValid(Info->Widget) && Info->Widget->IsActivated())
		{
			// Deactivate removes from stack but preserves the widget instance
			// Widget can be re-added later via AddWidgetInstance
			Info->Widget->DeactivateWidget();
			UE_LOG(LogInvUIManager, Log, TEXT("HidePersistentWidget: Deactivated %s (instance preserved)"),
				*WidgetClass->GetName());
		}
	}
}

bool UInv_UIManagerSubsystem::IsPersistentWidgetActive(TSubclassOf<UCommonActivatableWidget> WidgetClass) const
{
	if (!WidgetClass)
	{
		return false;
	}

	if (const FPersistentWidgetInfo* Info = PersistentWidgets.Find(WidgetClass))
	{
		if (IsValid(Info->Widget))
		{
			return Info->Widget->IsActivated();
		}
	}
	return false;
}

// ============================================
// Selection ViewModel
// ============================================

UInv_SelectionVM* UInv_UIManagerSubsystem::GetSelectionVM()
{
	// Create on first access (lazy initialization)
	if (!SelectionVM)
	{
		SelectionVM = NewObject<UInv_SelectionVM>(this, UInv_SelectionVM::StaticClass());
		UE_LOG(LogInvUIManager, Log, TEXT("GetSelectionVM: Created SelectionVM for local player"));
	}
	return SelectionVM;
}
