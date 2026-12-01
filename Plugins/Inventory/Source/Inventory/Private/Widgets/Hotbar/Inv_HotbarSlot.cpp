#include "Widgets/Hotbar/Inv_HotbarSlot.h"
#include "ViewModels/Inv_HotbarSlotVM.h"
#include "ViewModels/Inv_SelectionVM.h"
#include "InventoryManagement/Utils/Inv_InventoryStatics.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"

void UInv_HotbarSlot::BindToViewModel(UInv_HotbarSlotVM* InViewModel)
{
	BoundViewModel = InViewModel;

	if (BoundViewModel)
	{
		SlotIndex = BoundViewModel->SlotIndex;
	}

	// Notify Blueprint to set up bindings
	OnViewModelSet(BoundViewModel);
}

void UInv_HotbarSlot::HandleClicked()
{
	if (BoundViewModel)
	{
		// Use ViewModel's integrated click handler with SelectionVM
		UInv_SelectionVM* Selection = GetSelectionVM();
		BoundViewModel->HandleClick(Selection, bReadOnly);
	}

	// Call Blueprint event
	BP_OnClicked();
}

void UInv_HotbarSlot::HandleHovered()
{
	if (BoundViewModel)
	{
		UInv_SelectionVM* Selection = GetSelectionVM();
		BoundViewModel->HandleHover(Selection, bReadOnly);
	}

	// Call base Blueprint event
	BP_OnHovered();
}

void UInv_HotbarSlot::HandleUnhovered()
{
	if (BoundViewModel)
	{
		BoundViewModel->HandleUnhover();
	}

	// Call base Blueprint event
	BP_OnUnhovered();
}

void UInv_HotbarSlot::HandleContextAction()
{
	if (BoundViewModel)
	{
		// Use the item in this slot
		BoundViewModel->RequestUse();
	}

	// Call Blueprint event
	BP_OnContextAction();
}

UInv_SelectionVM* UInv_HotbarSlot::GetSelectionVM()
{
	if (!CachedSelectionVM)
	{
		CachedSelectionVM = UInv_InventoryStatics::GetLocalSelectionVM(this);
	}
	return CachedSelectionVM;
}
