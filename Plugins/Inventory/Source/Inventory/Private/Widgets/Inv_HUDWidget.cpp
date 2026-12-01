#include "Widgets/Inv_HUDWidget.h"

#include "InventoryManagement/Components/Inv_InventoryComponent.h"
#include "InventoryManagement/Utils/Inv_InventoryStatics.h"
#include "Widgets/HUD/Inv_InfoMessage.h"

DEFINE_LOG_CATEGORY_STATIC(LogInvHUDWidget, Log, All);

UInv_HUDWidget::UInv_HUDWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// HUD should never take focus or affect input
	SetIsFocusable(false);
}

void UInv_HUDWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	UE_LOG(LogInvHUDWidget, Log, TEXT("HUDWidget::NativeOnInitialized"));

	UInv_InventoryComponent* InventoryComponent = UInv_InventoryStatics::GetInventoryComponent(GetOwningPlayer());
	if (IsValid(InventoryComponent))
	{
		InventoryComponent->OnNoRoomInInventory.AddDynamic(this, &ThisClass::OnNoRoom);
		UE_LOG(LogInvHUDWidget, Log, TEXT("  Bound to InventoryComponent OnNoRoomInInventory"));
	}

	UE_LOG(LogInvHUDWidget, Log, TEXT("  InfoMessage: %s"), InfoMessage ? TEXT("Valid") : TEXT("NULL"));
}

TOptional<FUIInputConfig> UInv_HUDWidget::GetDesiredInputConfig() const
{
	// HUD must explicitly request Game mode to prevent CommonUI from defaulting to Menu
	// This keeps game input active while HUD is displayed
	FUIInputConfig Config(ECommonInputMode::Game, EMouseCaptureMode::CapturePermanently);
	Config.bIgnoreMoveInput = false;
	Config.bIgnoreLookInput = false;
	return Config;
}

void UInv_HUDWidget::NativeOnActivated()
{
	Super::NativeOnActivated();
	UE_LOG(LogInvHUDWidget, Log, TEXT("HUDWidget::NativeOnActivated"));
}

void UInv_HUDWidget::NativeOnDeactivated()
{
	Super::NativeOnDeactivated();
	UE_LOG(LogInvHUDWidget, Log, TEXT("HUDWidget::NativeOnDeactivated"));
}

void UInv_HUDWidget::OnNoRoom()
{
	if (!IsValid(InfoMessage)) return;
	InfoMessage->SetMessage(FText::FromString("there is no room in the inventory"));
}
