#include "Items/Fragments/Inv_ItemDynamicFragment.h"
#include "Items/Fragments/Inv_DynamicFragmentTickManager.h"
#include "ViewModels/Fragments/Inv_FragmentVMs.h"
#include "Net/UnrealNetwork.h"

DEFINE_LOG_CATEGORY_STATIC(LogDynamicFragment, Log, All);

// ============================================
// Base Dynamic Fragment UObject
// ============================================

void UInv_DynamicFragment::OnManifest()
{
	if (UseTickManager())
	{
		RegisterWithTickManager();
	}
}

void UInv_DynamicFragment::BeginDestroy()
{
	if (UseTickManager())
	{
		UnregisterFromTickManager();
	}
	Super::BeginDestroy();
}

void UInv_DynamicFragment::RegisterWithTickManager()
{
	if (UWorld* World = GetWorld())
	{
		if (UInv_DynamicFragmentTickManager* TickManager = UInv_DynamicFragmentTickManager::Get(World))
		{
			TickManager->RegisterFragment(this);
		}
	}
}

void UInv_DynamicFragment::UnregisterFromTickManager()
{
	if (UWorld* World = GetWorld())
	{
		if (UInv_DynamicFragmentTickManager* TickManager = UInv_DynamicFragmentTickManager::Get(World))
		{
			TickManager->UnregisterFragment(this);
		}
	}
}

void UInv_DynamicFragment::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	UObject::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ThisClass, FragmentTag);
}


// ============================================
// Tick Fragment UObject
// ============================================

void UInv_TickFragment::SetShouldTick(bool bEnabled)
{
	bShouldTick = bEnabled;
}

void UInv_TickFragment::Tick(float DeltaTime)
{
	if (!bShouldTick) return;

	TimeSinceLastTick += DeltaTime;
	if (TimeSinceLastTick >= TickPeriod)
	{
		TimeSinceLastTick -= TickPeriod;
		OnTickPeriodElapsed();
	}
}

void UInv_TickFragment::OnTickPeriodElapsed()
{
	OnTick.Broadcast();
}

void UInv_TickFragment::CopyRuntimeStateFrom(const UInv_DynamicFragment* SourceFragment)
{
	if (const UInv_TickFragment* SourceTick = Cast<UInv_TickFragment>(SourceFragment))
	{
		bShouldTick = SourceTick->bShouldTick;
		TickPeriod = SourceTick->TickPeriod;
		TimeSinceLastTick = SourceTick->TimeSinceLastTick;
		UE_LOG(LogDynamicFragment, Log, TEXT("TickFragment: Copied state (bShouldTick=%s, TickPeriod=%.2f)"),
			bShouldTick ? TEXT("true") : TEXT("false"), TickPeriod);
	}
}

void UInv_TickFragment::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ThisClass, bShouldTick);
	DOREPLIFETIME(ThisClass, TickPeriod);
}


// ============================================
// Timer Fragment UObject
// ============================================

void UInv_TimerFragment::OnManifest()
{
	Super::OnManifest();
	if (bAutoStart)
	{
		StartTimer();
	}
}

void UInv_TimerFragment::StartTimer()
{
	bIsRunning = true;
	UE_LOG(LogDynamicFragment, Log, TEXT("Timer started: Duration=%.2f, Remaining=%.2f"), Duration, RemainingTime);
}

void UInv_TimerFragment::PauseTimer()
{
	bIsRunning = false;
	UE_LOG(LogDynamicFragment, Log, TEXT("Timer paused: Remaining=%.2f"), RemainingTime);
}

void UInv_TimerFragment::ResetTimer()
{
	RemainingTime = Duration;
	UE_LOG(LogDynamicFragment, Log, TEXT("Timer reset: Duration=%.2f"), Duration);
}

void UInv_TimerFragment::SetDuration(float NewDuration)
{
	Duration = FMath::Max(0.0f, NewDuration);
	RemainingTime = Duration;
}

void UInv_TimerFragment::OnTickPeriodElapsed()
{
	// Update remaining time
	RemainingTime = FMath::Max(0.0f, RemainingTime - TickPeriod);

	// Broadcast tick (inherited from TickFragment) - VMs listen to this
	OnTick.Broadcast();

	// Check for completion
	if (RemainingTime <= 0.0f)
	{
		OnTimerComplete();
	}
}

void UInv_TimerFragment::OnTimerComplete()
{
	UE_LOG(LogDynamicFragment, Log, TEXT("Timer complete!"));
	OnComplete.Broadcast();

	if (bLooping)
	{
		RemainingTime = Duration;
		UE_LOG(LogDynamicFragment, Log, TEXT("Timer looping: Reset to %.2f"), Duration);
	}
	else
	{
		bIsRunning = false;
	}
}

UInv_FragmentVM* UInv_TimerFragment::CreateFragmentVM(UObject* Outer)
{
	UInv_TimerVM* TimerVM = NewObject<UInv_TimerVM>(Outer);

	// Set the fragment tag for container matching
	TimerVM->FragmentTag = FragmentTag;

	// Store reference to this fragment for update callbacks
	TimerVM->SourceFragment = this;

	// Initialize with current values
	TimerVM->RefreshFromTimerFragment(
		GetProgress(),
		RemainingTime,
		Duration,
		!bIsRunning,
		RemainingTime <= 0.0f
	);

	// Bind to OnTick delegate to update VM when fragment ticks
	OnTick.AddDynamic(TimerVM, &UInv_TimerVM::HandleFragmentTick);

	UE_LOG(LogDynamicFragment, Log, TEXT("Created TimerVM for fragment %s"), *FragmentTag.ToString());

	return TimerVM;
}

void UInv_TimerFragment::CopyRuntimeStateFrom(const UInv_DynamicFragment* SourceFragment)
{
	// Call parent to copy tick state
	Super::CopyRuntimeStateFrom(SourceFragment);

	if (const UInv_TimerFragment* SourceTimer = Cast<UInv_TimerFragment>(SourceFragment))
	{
		Duration = SourceTimer->Duration;
		RemainingTime = SourceTimer->RemainingTime;
		bIsRunning = SourceTimer->bIsRunning;
		bLooping = SourceTimer->bLooping;
		bAutoStart = SourceTimer->bAutoStart;
		UE_LOG(LogDynamicFragment, Log, TEXT("TimerFragment: Copied state (Duration=%.2f, RemainingTime=%.2f, bIsRunning=%s)"),
			Duration, RemainingTime, bIsRunning ? TEXT("true") : TEXT("false"));
	}
}

void UInv_TimerFragment::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ThisClass, Duration);
	DOREPLIFETIME(ThisClass, RemainingTime);
	DOREPLIFETIME(ThisClass, bIsRunning);
	DOREPLIFETIME(ThisClass, bLooping);
}


// ============================================
// Perishable Fragment UObject
// ============================================

void UInv_PerishableFragment::OnTimerComplete()
{
	bIsSpoiled = true;
	UE_LOG(LogDynamicFragment, Log, TEXT("Item spoiled! Behavior: %d"), static_cast<int32>(SpoilBehavior));

	// Call parent to broadcast OnComplete
	Super::OnTimerComplete();

	// Handle spoil behavior
	switch (SpoilBehavior)
	{
	case EInv_SpoilBehavior::MarkSpoiled:
		// Already marked above
		break;

	case EInv_SpoilBehavior::StopTicking:
		SetShouldTick(false);
		UnregisterFromTickManager();
		break;

	case EInv_SpoilBehavior::DestroyItem:
		// TODO: Get owning item and destroy it
		UE_LOG(LogDynamicFragment, Warning, TEXT("DestroyItem not yet implemented"));
		break;

	case EInv_SpoilBehavior::ConvertToSpoiled:
		// TODO: Convert item to spoiled version using SpoiledItemType
		UE_LOG(LogDynamicFragment, Warning, TEXT("ConvertToSpoiled not yet implemented - would convert to: %s"), *SpoiledItemType.ToString());
		break;
	}
}

void UInv_PerishableFragment::CopyRuntimeStateFrom(const UInv_DynamicFragment* SourceFragment)
{
	// Call parent to copy timer state (Duration, RemainingTime, bIsRunning, etc.)
	Super::CopyRuntimeStateFrom(SourceFragment);

	if (const UInv_PerishableFragment* SourcePerishable = Cast<UInv_PerishableFragment>(SourceFragment))
	{
		SpoilBehavior = SourcePerishable->SpoilBehavior;
		SpoiledItemType = SourcePerishable->SpoiledItemType;
		bIsSpoiled = SourcePerishable->bIsSpoiled;
		UE_LOG(LogDynamicFragment, Log, TEXT("PerishableFragment: Copied state (bIsSpoiled=%s, Freshness=%.2f)"),
			bIsSpoiled ? TEXT("true") : TEXT("false"), GetFreshness());
	}
}

void UInv_PerishableFragment::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ThisClass, SpoilBehavior);
	DOREPLIFETIME(ThisClass, SpoiledItemType);
	DOREPLIFETIME(ThisClass, bIsSpoiled);
}

