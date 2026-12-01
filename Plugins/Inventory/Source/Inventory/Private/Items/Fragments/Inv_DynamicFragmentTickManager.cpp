#include "Items/Fragments/Inv_DynamicFragmentTickManager.h"
#include "Items/Fragments/Inv_ItemDynamicFragment.h"

DEFINE_LOG_CATEGORY_STATIC(LogDynamicFragmentTick, Log, All);

UInv_DynamicFragmentTickManager* UInv_DynamicFragmentTickManager::Get(const UWorld* World)
{
	if (!World) return nullptr;
	return World->GetSubsystem<UInv_DynamicFragmentTickManager>();
}

void UInv_DynamicFragmentTickManager::RegisterFragment(UInv_DynamicFragment* Fragment)
{
	if (!Fragment) return;

	if (!RegisteredFragments.Contains(Fragment))
	{
		RegisteredFragments.Add(Fragment);
		UE_LOG(LogDynamicFragmentTick, Verbose, TEXT("Registered fragment: %s (Total: %d)"),
			*Fragment->GetClass()->GetName(), RegisteredFragments.Num());
	}
}

void UInv_DynamicFragmentTickManager::UnregisterFragment(UInv_DynamicFragment* Fragment)
{
	if (!Fragment) return;

	if (RegisteredFragments.Contains(Fragment))
	{
		PendingRemoval.Add(Fragment);
		UE_LOG(LogDynamicFragmentTick, Verbose, TEXT("Unregistered fragment: %s"), *Fragment->GetClass()->GetName());
	}
}

bool UInv_DynamicFragmentTickManager::IsFragmentRegistered(UInv_DynamicFragment* Fragment) const
{
	return Fragment && RegisteredFragments.Contains(Fragment);
}

void UInv_DynamicFragmentTickManager::Tick(float DeltaTime)
{
	// Process pending removals
	for (const TObjectPtr<UInv_DynamicFragment>& Fragment : PendingRemoval)
	{
		RegisteredFragments.Remove(Fragment);
	}
	PendingRemoval.Empty();

	// Tick all registered fragments
	for (const TObjectPtr<UInv_DynamicFragment>& Fragment : RegisteredFragments)
	{
		if (IsValid(Fragment) && Fragment->ShouldTick())
		{
			Fragment->Tick(DeltaTime);
		}
	}
}

TStatId UInv_DynamicFragmentTickManager::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UInv_DynamicFragmentTickManager, STATGROUP_Tickables);
}

void UInv_DynamicFragmentTickManager::Deinitialize()
{
	RegisteredFragments.Empty();
	PendingRemoval.Empty();
	Super::Deinitialize();
}
