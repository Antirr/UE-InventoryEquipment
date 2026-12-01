#include "Widgets/Inventory/Slots/Inv_Slot.h"
#include "Components/SizeBox.h"
#include "Components/Overlay.h"
#include "Components/NamedSlot.h"
#include "Components/Image.h"

UInv_Slot::UInv_Slot(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

// ============================================
// Lifecycle
// ============================================

void UInv_Slot::NativePreConstruct()
{
	Super::NativePreConstruct();
	ApplySlotSize();
}

void UInv_Slot::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	// Start with selection hidden
	SetSelectionVisible(false);
}

// ============================================
// Size Configuration
// ============================================

void UInv_Slot::SetSlotSize(float Size)
{
	SlotSize = FMath::Max(Size, 16.f);
	ApplySlotSize();
}

void UInv_Slot::ApplySlotSize()
{
	if (SizeBox_Root)
	{
		SizeBox_Root->SetWidthOverride(SlotSize);
		SizeBox_Root->SetHeightOverride(SlotSize);
	}
}

// ============================================
// Selection Visual
// ============================================

void UInv_Slot::SetSelectionVisible(bool bVisible)
{
	if (Image_Selection)
	{
		Image_Selection->SetVisibility(bVisible ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
}

bool UInv_Slot::IsSelectionVisible() const
{
	if (Image_Selection)
	{
		return Image_Selection->GetVisibility() != ESlateVisibility::Collapsed;
	}
	return false;
}
