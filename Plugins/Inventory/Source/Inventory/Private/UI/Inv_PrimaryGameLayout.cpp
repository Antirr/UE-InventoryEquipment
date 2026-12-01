#include "UI/Inv_PrimaryGameLayout.h"
#include "UI/Inv_UITags.h"
#include "CommonActivatableWidget.h"
#include "Widgets/CommonActivatableWidgetContainer.h"
#include "GameFramework/PlayerController.h"

UInv_PrimaryGameLayout* UInv_PrimaryGameLayout::GetPrimaryGameLayoutForPlayer(const APlayerController* PC)
{
	if (!PC)
	{
		return nullptr;
	}

	// Find the primary game layout in the player's viewport
	// This assumes the layout is added to the player's screen via the UI Manager Subsystem
	for (TObjectIterator<UInv_PrimaryGameLayout> It; It; ++It)
	{
		UInv_PrimaryGameLayout* Layout = *It;
		if (Layout->GetOwningPlayer() == PC)
		{
			return Layout;
		}
	}

	return nullptr;
}

void UInv_PrimaryGameLayout::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	// Register layer stacks with their corresponding tags
	// Order (bottom to top): Game < Menu < Overlay < Modal
	if (Stack_Game)
	{
		RegisterLayer(InvUITags::Layer_Game, Stack_Game);
	}

	if (Stack_Menu)
	{
		RegisterLayer(InvUITags::Layer_Menu, Stack_Menu);
	}

	if (Stack_Overlay)
	{
		RegisterLayer(InvUITags::Layer_Overlay, Stack_Overlay);
	}

	if (Stack_Modal)
	{
		RegisterLayer(InvUITags::Layer_Modal, Stack_Modal);
	}
}

void UInv_PrimaryGameLayout::RegisterLayer(FGameplayTag LayerTag, UCommonActivatableWidgetStack* Stack)
{
	if (LayerTag.IsValid() && Stack)
	{
		LayerStacks.Add(LayerTag, Stack);
	}
}

UCommonActivatableWidgetStack* UInv_PrimaryGameLayout::GetStackForLayer(FGameplayTag LayerTag) const
{
	if (const TObjectPtr<UCommonActivatableWidgetStack>* FoundStack = LayerStacks.Find(LayerTag))
	{
		return *FoundStack;
	}

	return nullptr;
}

UCommonActivatableWidget* UInv_PrimaryGameLayout::PushWidgetToLayer(FGameplayTag LayerTag, TSubclassOf<UCommonActivatableWidget> WidgetClass)
{
	if (!WidgetClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("PushWidgetToLayer: Invalid widget class"));
		return nullptr;
	}

	// Verify the class actually inherits from UCommonActivatableWidget
	if (!WidgetClass->IsChildOf(UCommonActivatableWidget::StaticClass()))
	{
		UE_LOG(LogTemp, Error, TEXT("PushWidgetToLayer: Widget class %s does not inherit from UCommonActivatableWidget"), *WidgetClass->GetName());
		return nullptr;
	}

	UCommonActivatableWidgetStack* Stack = GetStackForLayer(LayerTag);
	if (!Stack)
	{
		UE_LOG(LogTemp, Warning, TEXT("PushWidgetToLayer: No stack found for layer tag %s. Available layers:"), *LayerTag.ToString());
		for (const auto& Pair : LayerStacks)
		{
			UE_LOG(LogTemp, Warning, TEXT("  - %s: %s"), *Pair.Key.ToString(), Pair.Value ? TEXT("Valid") : TEXT("NULL"));
		}
		return nullptr;
	}

	UCommonActivatableWidget* Widget = Stack->AddWidget(WidgetClass);
	if (!Widget)
	{
		UE_LOG(LogTemp, Error, TEXT("PushWidgetToLayer: AddWidget returned nullptr for class %s"), *WidgetClass->GetName());
	}
	return Widget;
}

bool UInv_PrimaryGameLayout::AddWidgetInstanceToLayer(FGameplayTag LayerTag, UCommonActivatableWidget* Widget)
{
	if (!Widget)
	{
		UE_LOG(LogTemp, Warning, TEXT("AddWidgetInstanceToLayer: Invalid widget"));
		return false;
	}

	UCommonActivatableWidgetStack* Stack = GetStackForLayer(LayerTag);
	if (!Stack)
	{
		UE_LOG(LogTemp, Warning, TEXT("AddWidgetInstanceToLayer: No stack found for layer tag %s"), *LayerTag.ToString());
		return false;
	}

	// AddWidgetInstance re-adds an existing widget to the container
	// This is used for persistent widgets that are deactivated but not destroyed
	Stack->AddWidgetInstance(*Widget);
	UE_LOG(LogTemp, Log, TEXT("AddWidgetInstanceToLayer: Re-added %s to layer %s"), *Widget->GetName(), *LayerTag.ToString());
	return true;
}

void UInv_PrimaryGameLayout::PopWidgetFromLayer(FGameplayTag LayerTag)
{
	UCommonActivatableWidgetStack* Stack = GetStackForLayer(LayerTag);
	if (!Stack)
	{
		return;
	}

	if (UCommonActivatableWidget* TopWidget = Stack->GetActiveWidget())
	{
		TopWidget->DeactivateWidget();
	}
}

void UInv_PrimaryGameLayout::PopWidget(UCommonActivatableWidget* Widget)
{
	if (Widget)
	{
		Widget->DeactivateWidget();
	}
}

bool UInv_PrimaryGameLayout::IsLayerActive(FGameplayTag LayerTag) const
{
	if (UCommonActivatableWidgetStack* Stack = GetStackForLayer(LayerTag))
	{
		return Stack->GetActiveWidget() != nullptr;
	}

	return false;
}
