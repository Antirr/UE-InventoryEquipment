#include "Items/Components/Inv_ItemComponent.h"

#include "InventoryManagement/Components/Inv_InventoryComponent.h"
#include "Items/Actors/Inv_ItemWorldActor.h"

#if WITH_EDITOR
#include "Editor.h"
#endif
#include "Items/Utils/Inv_ItemDataUtils.h"
#include "Items/Fragments/Inv_ItemFragment.h"
#include "Items/Inv_InventoryItem.h"
#include "Net/UnrealNetwork.h"

#if WITH_EDITOR
namespace
{
	uint32 ComputeFragmentHash(const TInstancedStruct<FInv_ItemFragment>& Fragment)
	{
		if (!Fragment.IsValid())
		{
			return 0;
		}

		const UScriptStruct* ScriptStruct = Fragment.GetScriptStruct();
		const uint8* Memory = Fragment.GetMemory();
		if (!ScriptStruct || !Memory)
		{
			return 0;
		}

		// Hash the struct type and its memory contents
		uint32 Hash = GetTypeHash(ScriptStruct->GetFName());
		const int32 StructSize = ScriptStruct->GetStructureSize();

		// Simple memory hash
		for (int32 i = 0; i < StructSize; ++i)
		{
			Hash = HashCombine(Hash, Memory[i]);
		}

		return Hash;
	}

	/**
	 * Static registry for dirty fragment state.
	 * This survives object reconstructions within the same editor session.
	 * Key: Component's full path name (stable across reconstructions)
	 * Value: Set of dirty fragment indices
	 */
	TMap<FString, TSet<int32>> GDirtyFragmentRegistry;

	FString GetComponentKey(const UInv_ItemComponent* Component)
	{
		if (!Component || !Component->GetOwner())
		{
			return FString();
		}
		// Use owner path + component name for a stable key
		return Component->GetOwner()->GetPathName() + TEXT(".") + Component->GetName();
	}
}
#endif

UInv_ItemComponent::UInv_ItemComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UInv_ItemComponent::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ThisClass, ItemDataHandle);
	DOREPLIFETIME(ThisClass, ItemManifest);
}

bool UInv_ItemComponent::IsDirty() const
{
#if WITH_EDITOR
	return DirtyFragmentIndices.Num() > 0;
#else
	return false;
#endif
}

void UInv_ItemComponent::BeginPlay()
{
	Super::BeginPlay();

	// Only initialize from DataTable on server
	if (GetOwner()->HasAuthority())
	{
		InitializeFromDataTable();

		// Auto-manifest if not already done (for world items that need active fragments)
		if (!CachedInventoryItem && ItemManifest.GetFragments().Num() > 0)
		{
			ManifestFragments();
		}

		// Debug logging if enabled
		if (bDebugLogFragments)
		{
			LogFragmentDebugInfo(TEXT("BeginPlay"));
		}
	}
}

// ============================================
// Data Access
// ============================================

FInv_ItemManifest& UInv_ItemComponent::GetItemManifestMutable()
{
	// Getting mutable access implies intent to modify - mark as dirty
	MarkDirty();
	return ItemManifest;
}

// ============================================
// Initialization
// ============================================

void UInv_ItemComponent::InitFromDataTable(const FDataTableRowHandle& Handle)
{
	ItemDataHandle = Handle;
#if WITH_EDITOR
	DirtyFragmentIndices.Empty();
#endif
	InitializeFromDataTable();
}

void UInv_ItemComponent::InitItemManifest(FInv_ItemManifest CopiedManifest)
{
	// When initialized with a manifest directly (e.g., dropped items)
	ItemManifest = CopiedManifest;

	// Tell owning actor to update mesh from this manifest
	// This is needed because BeginPlay already ran before this was called
	if (AActor* Owner = GetOwner())
	{
		if (AInv_ItemWorldActor* WorldActor = Cast<AInv_ItemWorldActor>(Owner))
		{
			WorldActor->RefreshMeshFromManifest();
		}
	}

#if WITH_EDITOR
	MarkDirty();
#endif
}

void UInv_ItemComponent::InitWithInventoryItem(UInv_InventoryItem* InInventoryItem)
{
	if (!IsValid(InInventoryItem))
	{
		UE_LOG(LogTemp, Warning, TEXT("ItemComponent::InitWithInventoryItem - Invalid InventoryItem passed"));
		return;
	}

	// Take ownership of the existing InventoryItem
	CachedInventoryItem = InInventoryItem;

	// Re-outer to this component so it's owned by this world item
	CachedInventoryItem->Rename(nullptr, this);

	// Copy the manifest from the InventoryItem for mesh display
	ItemManifest = CachedInventoryItem->GetItemManifest();

	// Tell owning actor to update mesh from this manifest
	if (AActor* Owner = GetOwner())
	{
		if (AInv_ItemWorldActor* WorldActor = Cast<AInv_ItemWorldActor>(Owner))
		{
			WorldActor->RefreshMeshFromManifest();
		}
	}

	UE_LOG(LogTemp, Log, TEXT("ItemComponent::InitWithInventoryItem - Initialized with existing InventoryItem: %s"),
		*ItemManifest.GetItemType().ToString());

#if WITH_EDITOR
	MarkDirty();
#endif
}

void UInv_ItemComponent::ManifestFragments()
{
	if (CachedInventoryItem)
	{
		UE_LOG(LogTemp, Warning, TEXT("ItemComponent::ManifestFragments - Already manifested for %s"), *GetOwner()->GetName());
		return;
	}

	UE_LOG(LogTemp, Log, TEXT("ItemComponent::ManifestFragments - Creating InventoryItem for %s"), *GetOwner()->GetName());

	// Create full InventoryItem from the editor-configured manifest
	// Manifest() handles:
	// - Calling Manifest() on static fragments (randomization, etc.)
	// - Creating dynamic UObject fragments from Defs
	// - Calling OnManifest() on dynamic fragments (registers with TickManager, starts timers)
	// Note: ItemComponent's manifest is the authoritative source (configured in editor)
	// The InventoryItem gets its own copy with manifested values
	CachedInventoryItem = ItemManifest.Manifest(this);

	UE_LOG(LogTemp, Log, TEXT("ItemComponent::ManifestFragments - Complete for %s"), *GetOwner()->GetName());
}

UInv_InventoryItem* UInv_ItemComponent::TakeInventoryItem()
{
	UInv_InventoryItem* Item = CachedInventoryItem;
	CachedInventoryItem = nullptr;
	return Item;
}

void UInv_ItemComponent::InitializeFromDataTable()
{
	// Skip if no valid DataTable handle
	if (!UInv_ItemDataUtils::IsValidItemDataHandle(ItemDataHandle))
	{
		return;
	}

	// Build merged manifest from DataTable
	FInv_ItemManifest MergedManifest;
	if (UInv_ItemDataUtils::GetMergedManifestFromHandle(ItemDataHandle, MergedManifest))
	{
#if WITH_EDITOR
		// Only update non-dirty fragments
		const TArray<TInstancedStruct<FInv_ItemFragment>>& DataTableFragments = MergedManifest.GetFragments();
		TArray<TInstancedStruct<FInv_ItemFragment>>& LocalFragments = ItemManifest.GetFragmentsMutable();

		// If fragment count differs or no local fragments, just copy all non-dirty
		if (LocalFragments.Num() != DataTableFragments.Num())
		{
			// Resize local to match DataTable
			LocalFragments.SetNum(DataTableFragments.Num());
		}

		// Copy only non-dirty fragments
		for (int32 i = 0; i < DataTableFragments.Num(); ++i)
		{
			if (!DirtyFragmentIndices.Contains(i))
			{
				LocalFragments[i] = DataTableFragments[i];
			}
		}
#else
		ItemManifest = MergedManifest;
#endif
	}
}

// ============================================
// Dirty State Management
// ============================================

void UInv_ItemComponent::MarkDirty()
{
#if WITH_EDITOR
	// Mark all fragments as dirty (uses MarkFragmentDirty to update registry)
	const int32 FragmentCount = ItemManifest.GetFragments().Num();
	for (int32 i = 0; i < FragmentCount; ++i)
	{
		MarkFragmentDirty(i);
	}
#endif
}

// ============================================
// Interaction
// ============================================

void UInv_ItemComponent::PickedUp()
{
	OnPickedUp();
	GetOwner()->Destroy();
}

void UInv_ItemComponent::Interact_Implementation(APlayerController* Interactor)
{
	if (!Interactor) return;

	// Debug logging if enabled
	if (bDebugLogFragments)
	{
		LogFragmentDebugInfo(TEXT("Interact/Pickup"));
	}

	// Find InventoryComponent on the player controller
	UInv_InventoryComponent* InventoryComp = Interactor->FindComponentByClass<UInv_InventoryComponent>();
	if (InventoryComp)
	{
		InventoryComp->TryAddItem(this);
	}
}

void UInv_ItemComponent::LogFragmentDebugInfo(const FString& Context) const
{
	const FString OwnerName = GetOwner() ? GetOwner()->GetName() : TEXT("NoOwner");

	UE_LOG(LogTemp, Error, TEXT("=== FRAGMENT DEBUG [%s] - %s ==="), *Context, *OwnerName);
	UE_LOG(LogTemp, Error, TEXT("  ItemType: %s"), *ItemManifest.GetItemType().ToString());
	UE_LOG(LogTemp, Error, TEXT("  Fragment Count: %d"), ItemManifest.GetFragments().Num());

	int32 Index = 0;
	for (const TInstancedStruct<FInv_ItemFragment>& Fragment : ItemManifest.GetFragments())
	{
		if (!Fragment.IsValid())
		{
			UE_LOG(LogTemp, Error, TEXT("  [%d] INVALID FRAGMENT"), Index);
			Index++;
			continue;
		}

		const UScriptStruct* ScriptStruct = Fragment.GetScriptStruct();
		const FString FragmentTypeName = ScriptStruct ? ScriptStruct->GetName() : TEXT("Unknown");

		UE_LOG(LogTemp, Error, TEXT("  [%d] %s"), Index, *FragmentTypeName);

		// Special handling for StackableFragment
		if (FragmentTypeName.Contains(TEXT("Stackable")))
		{
			if (const FInv_StackableFragment* StackFrag = Fragment.GetPtr<FInv_StackableFragment>())
			{
				UE_LOG(LogTemp, Error, TEXT("      -> StackSize: %d, MaxStackSize: %d"),
					StackFrag->GetStackSize(), StackFrag->GetMaxStackSize());
			}
		}
		// Special handling for GridFragment
		else if (FragmentTypeName.Contains(TEXT("Grid")))
		{
			if (const FInv_GridFragment* GridFrag = Fragment.GetPtr<FInv_GridFragment>())
			{
				UE_LOG(LogTemp, Error, TEXT("      -> GridSize: %dx%d, Padding: %.1f"),
					GridFrag->GetGridSize().X, GridFrag->GetGridSize().Y, GridFrag->GetGridPadding());
			}
		}
		// Special handling for ImageFragment
		else if (FragmentTypeName.Contains(TEXT("Image")))
		{
			if (const FInv_ImageFragment* ImageFrag = Fragment.GetPtr<FInv_ImageFragment>())
			{
				UE_LOG(LogTemp, Error, TEXT("      -> Icon: %s"),
					ImageFrag->GetIcon() ? *ImageFrag->GetIcon()->GetName() : TEXT("nullptr"));
			}
		}
		// Special handling for TextFragment
		else if (FragmentTypeName.Contains(TEXT("Text")))
		{
			if (const FInv_TextFragment* TextFrag = Fragment.GetPtr<FInv_TextFragment>())
			{
				UE_LOG(LogTemp, Error, TEXT("      -> Text: %s"), *TextFrag->GetText().ToString());
			}
		}

		Index++;
	}

	// Also log CachedInventoryItem info if available
	if (CachedInventoryItem)
	{
		UE_LOG(LogTemp, Error, TEXT("  CachedInventoryItem: Valid"));
		UE_LOG(LogTemp, Error, TEXT("    -> TotalStackSize: %d"), CachedInventoryItem->GetTotalStackSize());
		UE_LOG(LogTemp, Error, TEXT("    -> InventoryItem Fragment Count: %d"),
			CachedInventoryItem->GetItemManifest().GetFragments().Num());

		// Check if InventoryItem has StackableFragment
		const FInv_StackableFragment* InvStackFrag = CachedInventoryItem->GetItemManifest().GetFragmentOfType<FInv_StackableFragment>();
		if (InvStackFrag)
		{
			UE_LOG(LogTemp, Error, TEXT("    -> InventoryItem StackableFragment: StackSize=%d, MaxStack=%d"),
				InvStackFrag->GetStackSize(), InvStackFrag->GetMaxStackSize());
		}
		else
		{
			UE_LOG(LogTemp, Error, TEXT("    -> InventoryItem StackableFragment: NOT FOUND"));
		}
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("  CachedInventoryItem: nullptr"));
	}

	UE_LOG(LogTemp, Error, TEXT("=== END FRAGMENT DEBUG ==="));
}

FText UInv_ItemComponent::GetInteractionMessage_Implementation() const
{
	return FText::FromString(PickupMessage);
}

bool UInv_ItemComponent::CanInteract_Implementation(APlayerController* Interactor) const
{
	// Items can always be interacted with
	return true;
}

// ============================================
// Editor
// ============================================

#if WITH_EDITOR

// ============================================
// Fragment-Level Dirty State
// ============================================

bool UInv_ItemComponent::IsFragmentDirty(int32 FragmentIndex) const
{
	return DirtyFragmentIndices.Contains(FragmentIndex);
}

bool UInv_ItemComponent::HasAnyDirtyFragments() const
{
	return DirtyFragmentIndices.Num() > 0;
}

void UInv_ItemComponent::MarkFragmentDirty(int32 FragmentIndex)
{
	if (FragmentIndex >= 0 && FragmentIndex < ItemManifest.GetFragments().Num())
	{
		DirtyFragmentIndices.Add(FragmentIndex);

		// Also store in static registry to survive object reconstruction
		const FString Key = GetComponentKey(this);
		if (!Key.IsEmpty())
		{
			GDirtyFragmentRegistry.FindOrAdd(Key).Add(FragmentIndex);
		}

		UpdateDirtyStateDisplay();
	}
}

void UInv_ItemComponent::ClearFragmentDirty(int32 FragmentIndex, bool bRefreshFromDataTable)
{
	DirtyFragmentIndices.Remove(FragmentIndex);

	// Also update static registry
	const FString Key = GetComponentKey(this);
	if (!Key.IsEmpty())
	{
		if (TSet<int32>* RegistrySet = GDirtyFragmentRegistry.Find(Key))
		{
			RegistrySet->Remove(FragmentIndex);
		}
	}

	if (bRefreshFromDataTable)
	{
		RefreshFragmentFromDataTable(FragmentIndex);
	}
	UpdateDirtyStateDisplay();
}

void UInv_ItemComponent::ClearAllDirtyFragments()
{
	DirtyFragmentIndices.Empty();

	// Also clear from static registry
	const FString Key = GetComponentKey(this);
	if (!Key.IsEmpty())
	{
		GDirtyFragmentRegistry.Remove(Key);
	}

	RefreshNonDirtyFragmentsFromDataTable();
	UpdateDirtyStateDisplay();
}

void UInv_ItemComponent::UpdateDirtyStateDisplay()
{
#if WITH_EDITORONLY_DATA
	if (DirtyFragmentIndices.Num() == 0)
	{
		DirtyFragmentsDisplay = TEXT("None (all clean)");
		return;
	}

	// Build a string showing dirty fragment indices with their types
	TArray<FString> DirtyEntries;
	const TArray<TInstancedStruct<FInv_ItemFragment>>& Fragments = ItemManifest.GetFragments();

	// Sort indices for consistent display
	TArray<int32> SortedIndices = DirtyFragmentIndices.Array();
	SortedIndices.Sort();

	for (int32 Index : SortedIndices)
	{
		FString FragmentTypeName = TEXT("Unknown");
		if (Index < Fragments.Num() && Fragments[Index].IsValid())
		{
			if (const UScriptStruct* ScriptStruct = Fragments[Index].GetScriptStruct())
			{
				FragmentTypeName = ScriptStruct->GetDisplayNameText().ToString();
			}
		}
		DirtyEntries.Add(FString::Printf(TEXT("[%d] %s"), Index, *FragmentTypeName));
	}

	DirtyFragmentsDisplay = FString::Join(DirtyEntries, TEXT(", "));
#endif
}

void UInv_ItemComponent::RefreshNonDirtyFragmentsFromDataTable()
{
	if (ItemDataHandle.IsNull())
	{
		return;
	}

	bIsRefreshingManifest = true;
	FInv_ItemManifest MergedManifest;
	if (UInv_ItemDataUtils::GetMergedManifestFromHandle(ItemDataHandle, MergedManifest))
	{
		Modify();

		// Save dirty fragments before overwriting
		TArray<TInstancedStruct<FInv_ItemFragment>> SavedDirtyFragments;
		TArray<int32> SavedDirtyIndices;
		for (int32 DirtyIndex : DirtyFragmentIndices)
		{
			if (DirtyIndex < ItemManifest.GetFragments().Num())
			{
				SavedDirtyFragments.Add(ItemManifest.GetFragments()[DirtyIndex]);
				SavedDirtyIndices.Add(DirtyIndex);
			}
		}

		// Copy entire manifest from DataTable (updates ItemType and all fragments)
		ItemManifest = MergedManifest;

		// Restore dirty fragments
		TArray<TInstancedStruct<FInv_ItemFragment>>& LocalFragments = ItemManifest.GetFragmentsMutable();
		for (int32 i = 0; i < SavedDirtyIndices.Num(); ++i)
		{
			const int32 DirtyIndex = SavedDirtyIndices[i];
			if (DirtyIndex < LocalFragments.Num())
			{
				LocalFragments[DirtyIndex] = SavedDirtyFragments[i];
			}
		}

		// Update cached hashes to match current state so PostEditChangeProperty
		// doesn't re-mark fragments as dirty
		CachedFragmentHashes.Empty();
		for (const TInstancedStruct<FInv_ItemFragment>& Fragment : LocalFragments)
		{
			CachedFragmentHashes.Add(ComputeFragmentHash(Fragment));
		}
	}
	bIsRefreshingManifest = false;
	UpdateDirtyStateDisplay();
}

void UInv_ItemComponent::RefreshFragmentFromDataTable(int32 FragmentIndex)
{
	if (ItemDataHandle.IsNull())
	{
		return;
	}

	bIsRefreshingManifest = true;
	FInv_ItemManifest MergedManifest;
	if (UInv_ItemDataUtils::GetMergedManifestFromHandle(ItemDataHandle, MergedManifest))
	{
		const TArray<TInstancedStruct<FInv_ItemFragment>>& DataTableFragments = MergedManifest.GetFragments();
		TArray<TInstancedStruct<FInv_ItemFragment>>& LocalFragments = ItemManifest.GetFragmentsMutable();

		if (FragmentIndex >= 0 && FragmentIndex < DataTableFragments.Num())
		{
			// Ensure local array is big enough
			if (FragmentIndex >= LocalFragments.Num())
			{
				LocalFragments.SetNum(FragmentIndex + 1);
			}

			Modify();
			LocalFragments[FragmentIndex] = DataTableFragments[FragmentIndex];

			// Update cached hash for this fragment
			if (FragmentIndex < CachedFragmentHashes.Num())
			{
				CachedFragmentHashes[FragmentIndex] = ComputeFragmentHash(LocalFragments[FragmentIndex]);
			}
		}
	}
	bIsRefreshingManifest = false;
}

// ============================================
// Editor Lifecycle
// ============================================

void UInv_ItemComponent::PostLoad()
{
	Super::PostLoad();

	// Restore dirty state from static registry (survives object reconstruction)
	const FString Key = GetComponentKey(this);
	if (!Key.IsEmpty())
	{
		if (const TSet<int32>* RegistrySet = GDirtyFragmentRegistry.Find(Key))
		{
			DirtyFragmentIndices = *RegistrySet;
		}
	}

	// Subscribe to DataTable modifications
	if (!DataTableChangedHandle.IsValid())
	{
		DataTableChangedHandle = FCoreUObjectDelegates::OnObjectModified.AddUObject(
			this, &UInv_ItemComponent::OnDataTableModified);
	}

	// Populate non-dirty fragments from DataTable when component loads in editor
	// (This also calls UpdateDirtyStateDisplay)
	RefreshNonDirtyFragmentsFromDataTable();
}

void UInv_ItemComponent::BeginDestroy()
{
	// Unsubscribe from DataTable modifications
	if (DataTableChangedHandle.IsValid())
	{
		FCoreUObjectDelegates::OnObjectModified.Remove(DataTableChangedHandle);
		DataTableChangedHandle.Reset();
	}

	Super::BeginDestroy();
}

void UInv_ItemComponent::OnDataTableModified(UObject* Object)
{
	// Check if the modified object is our DataTable
	if (ItemDataHandle.DataTable && ItemDataHandle.DataTable == Object)
	{
		// Defer the refresh with a small delay so the DataTable change is fully committed
		// OnObjectModified fires BEFORE the change is applied, so we need to wait
		if (GEditor)
		{
			FTimerHandle TimerHandle;
			GEditor->GetTimerManager()->SetTimer(
				TimerHandle,
				[WeakThis = TWeakObjectPtr<UInv_ItemComponent>(this)]()
				{
					if (UInv_ItemComponent* This = WeakThis.Get())
					{
						This->RefreshNonDirtyFragmentsFromDataTable();
					}
				},
				0.1f, // 100ms delay
				false // Don't loop
			);
		}
		else
		{
			// Fallback if GEditor not available
			RefreshNonDirtyFragmentsFromDataTable();
		}
	}
}

void UInv_ItemComponent::PreEditChange(FProperty* PropertyAboutToChange)
{
	Super::PreEditChange(PropertyAboutToChange);

	// Cache fragment hashes for comparison in PostEditChangeProperty
	CachedFragmentHashes.Empty();
	const TArray<TInstancedStruct<FInv_ItemFragment>>& Fragments = ItemManifest.GetFragments();
	for (const TInstancedStruct<FInv_ItemFragment>& Fragment : Fragments)
	{
		CachedFragmentHashes.Add(ComputeFragmentHash(Fragment));
	}
}

void UInv_ItemComponent::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	const FName PropertyName = PropertyChangedEvent.GetPropertyName();
	const FName MemberPropertyName = PropertyChangedEvent.MemberProperty ? PropertyChangedEvent.MemberProperty->GetFName() : NAME_None;

	// Skip if we're programmatically refreshing the manifest
	if (bIsRefreshingManifest)
	{
		Super::PostEditChangeProperty(PropertyChangedEvent);
		return;
	}

	// When ItemDataHandle changes in editor (RowName or DataTable), clear all dirty and refresh
	if (PropertyName == GET_MEMBER_NAME_CHECKED(FDataTableRowHandle, RowName) ||
		PropertyName == GET_MEMBER_NAME_CHECKED(FDataTableRowHandle, DataTable) ||
		MemberPropertyName == GET_MEMBER_NAME_CHECKED(UInv_ItemComponent, ItemDataHandle))
	{
		DirtyFragmentIndices.Empty();

		// Also clear from static registry
		const FString Key = GetComponentKey(this);
		if (!Key.IsEmpty())
		{
			GDirtyFragmentRegistry.Remove(Key);
		}

		RefreshNonDirtyFragmentsFromDataTable();
	}
	// When ItemManifest or any of its nested properties change - find which fragment changed
	else if (MemberPropertyName == GET_MEMBER_NAME_CHECKED(UInv_ItemComponent, ItemManifest))
	{
		// Compare current fragments to cached hashes to find which ones changed
		const TArray<TInstancedStruct<FInv_ItemFragment>>& Fragments = ItemManifest.GetFragments();

		// If fragment count changed, mark all as dirty
		if (Fragments.Num() != CachedFragmentHashes.Num())
		{
			DirtyFragmentIndices.Empty();

			// Also clear registry since we're repopulating
			const FString Key = GetComponentKey(this);
			if (!Key.IsEmpty())
			{
				GDirtyFragmentRegistry.Remove(Key);
			}

			for (int32 i = 0; i < Fragments.Num(); ++i)
			{
				MarkFragmentDirty(i); // This adds to both local and registry
			}
			UpdateDirtyStateDisplay();
		}
		else
		{
			// Compare each fragment hash to find which one changed
			for (int32 i = 0; i < Fragments.Num(); ++i)
			{
				const uint32 CurrentHash = ComputeFragmentHash(Fragments[i]);
				if (CurrentHash != CachedFragmentHashes[i])
				{
					MarkFragmentDirty(i);
				}
			}
		}
	}
	// PickupMessage and other properties don't need special handling

	Super::PostEditChangeProperty(PropertyChangedEvent);
}
#endif
