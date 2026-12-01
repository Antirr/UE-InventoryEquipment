#include "Items/Fragments/Inv_ItemDynamicFragmentDefinitions.h"
#include "Items/Fragments/Inv_ItemDynamicFragment.h"
#include "Items/Inv_InventoryItem.h"

// ============================================
// Tick Fragment Definition
// ============================================

UInv_DynamicFragment* FInv_TickFragmentDef::ManifestDynamic(UInv_InventoryItem* Item) const
{
	if (!Item) return nullptr;

	UInv_TickFragment* Fragment = NewObject<UInv_TickFragment>(Item);
	Fragment->SetFragmentTag(GetFragmentTag());
	Fragment->bShouldTick = bShouldTick;
	Fragment->TickPeriod = TickPeriod;

	Item->AddDynamicFragment(Fragment);
	return Fragment;
}


// ============================================
// Timer Fragment Definition
// ============================================

UInv_DynamicFragment* FInv_TimerFragmentDef::ManifestDynamic(UInv_InventoryItem* Item) const
{
	if (!Item) return nullptr;

	UInv_TimerFragment* Fragment = NewObject<UInv_TimerFragment>(Item);
	Fragment->SetFragmentTag(GetFragmentTag());
	Fragment->bShouldTick = bShouldTick;
	Fragment->TickPeriod = TickPeriod;
	Fragment->Duration = Duration;
	Fragment->RemainingTime = Duration;
	Fragment->bLooping = bLooping;
	Fragment->bAutoStart = bAutoStart;

	Item->AddDynamicFragment(Fragment);
	return Fragment;
}


// ============================================
// Perishable Fragment Definition
// ============================================

UInv_DynamicFragment* FInv_PerishableFragmentDef::ManifestDynamic(UInv_InventoryItem* Item) const
{
	if (!Item) return nullptr;

	UInv_PerishableFragment* Fragment = NewObject<UInv_PerishableFragment>(Item);
	Fragment->SetFragmentTag(GetFragmentTag());
	Fragment->bShouldTick = bShouldTick;
	Fragment->TickPeriod = TickPeriod;
	Fragment->Duration = Duration;
	Fragment->RemainingTime = Duration;
	Fragment->bLooping = false; // Perishables don't loop
	Fragment->bAutoStart = bAutoStart;
	Fragment->SpoilBehavior = SpoilBehavior;
	Fragment->SpoiledItemType = SpoiledItemType;

	Item->AddDynamicFragment(Fragment);
	return Fragment;
}

