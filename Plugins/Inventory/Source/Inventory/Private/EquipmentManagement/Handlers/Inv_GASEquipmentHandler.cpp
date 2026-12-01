#include "EquipmentManagement/Handlers/Inv_GASEquipmentHandler.h"
#include "EquipmentManagement/Inv_EquipmentComponent.h"
#include "Effects/Inv_EffectMediator.h"
#include "Items/Inv_InventoryItem.h"
#include "Items/Fragments/Inv_ItemFragment.h"
#include "Items/Inv_ItemTags.h"
#include "SetBonus/Inv_SetDefinition.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemInterface.h"
#include "GameFramework/PlayerState.h"

UInv_GASEquipmentHandler::UInv_GASEquipmentHandler()
{
}

void UInv_GASEquipmentHandler::Initialize(UInv_EquipmentComponent* OwningComponent)
{
	Super::Initialize(OwningComponent);

	// Initialize mediator after a brief delay to ensure ASC is ready
	if (UWorld* World = OwningComponent->GetWorld())
	{
		World->GetTimerManager().SetTimerForNextTick([this]()
		{
			InitializeMediator();
		});
	}
}

void UInv_GASEquipmentHandler::Deinitialize()
{
	// Clean up all effects
	if (EffectMediator)
	{
		EffectMediator->ClearAllEffects();
	}

	Super::Deinitialize();
}

void UInv_GASEquipmentHandler::InitializeMediator()
{
	UAbilitySystemComponent* ASC = FindASC();
	if (!ASC)
	{
		UE_LOG(LogTemp, Warning, TEXT("GASEquipmentHandler: Could not find ASC on owner"));
		return;
	}

	CachedASC = ASC;

	// Create and initialize mediator
	EffectMediator = NewObject<UInv_EffectMediator>(this);
	EffectMediator->Initialize(ASC);

	UE_LOG(LogTemp, Log, TEXT("GASEquipmentHandler: Initialized mediator with ASC"));
}

UAbilitySystemComponent* UInv_GASEquipmentHandler::FindASC() const
{
	AActor* Owner = GetOwningActor();
	if (!Owner)
	{
		return nullptr;
	}

	// Try AbilitySystemInterface first
	if (IAbilitySystemInterface* ASI = Cast<IAbilitySystemInterface>(Owner))
	{
		if (UAbilitySystemComponent* ASC = ASI->GetAbilitySystemComponent())
		{
			UE_LOG(LogTemp, Log, TEXT("FindASC: Found ASC via Owner's IAbilitySystemInterface"));
			return ASC;
		}
	}

	// Try the pawn if owner is a controller
	if (AController* Controller = Cast<AController>(Owner))
	{
		// Check PlayerState first (common GAS pattern)
		if (APlayerController* PC = Cast<APlayerController>(Controller))
		{
			if (APlayerState* PS = PC->GetPlayerState<APlayerState>())
			{
				if (IAbilitySystemInterface* PSASI = Cast<IAbilitySystemInterface>(PS))
				{
					if (UAbilitySystemComponent* ASC = PSASI->GetAbilitySystemComponent())
					{
						UE_LOG(LogTemp, Log, TEXT("FindASC: Found ASC via PlayerState's IAbilitySystemInterface"));
						return ASC;
					}
				}
				// Fallback: find component directly on PlayerState
				if (UAbilitySystemComponent* ASC = PS->FindComponentByClass<UAbilitySystemComponent>())
				{
					UE_LOG(LogTemp, Log, TEXT("FindASC: Found ASC directly on PlayerState"));
					return ASC;
				}
			}
		}

		// Check pawn
		if (APawn* Pawn = Controller->GetPawn())
		{
			if (IAbilitySystemInterface* PawnASI = Cast<IAbilitySystemInterface>(Pawn))
			{
				if (UAbilitySystemComponent* ASC = PawnASI->GetAbilitySystemComponent())
				{
					UE_LOG(LogTemp, Log, TEXT("FindASC: Found ASC via Pawn's IAbilitySystemInterface"));
					return ASC;
				}
			}
			// Fallback: find component directly on pawn
			if (UAbilitySystemComponent* ASC = Pawn->FindComponentByClass<UAbilitySystemComponent>())
			{
				UE_LOG(LogTemp, Log, TEXT("FindASC: Found ASC directly on Pawn"));
				return ASC;
			}
		}
	}

	// Fallback: find component directly on owner
	if (UAbilitySystemComponent* ASC = Owner->FindComponentByClass<UAbilitySystemComponent>())
	{
		UE_LOG(LogTemp, Log, TEXT("FindASC: Found ASC directly on Owner"));
		return ASC;
	}

	UE_LOG(LogTemp, Warning, TEXT("FindASC: Could not find ASC anywhere!"));
	return nullptr;
}

void UInv_GASEquipmentHandler::OnItemEquippedToSlot(UInv_InventoryItem* Item, const FInv_EquipSlotKey& SlotKey, const FInv_EquipmentFragment* Fragment)
{
	Super::OnItemEquippedToSlot(Item, SlotKey, Fragment);

	UE_LOG(LogTemp, Log, TEXT("GASEquipmentHandler::OnItemEquippedToSlot: Item=%s, EffectMediator=%s, CachedASC=%s"),
		Item ? *Item->GetName() : TEXT("nullptr"),
		EffectMediator ? TEXT("Valid") : TEXT("nullptr"),
		CachedASC.IsValid() ? TEXT("Valid") : TEXT("nullptr"));

	if (!Item || !EffectMediator || !Fragment)
	{
		UE_LOG(LogTemp, Warning, TEXT("GASEquipmentHandler::OnItemEquippedToSlot: Early return - Item=%s, EffectMediator=%s, Fragment=%s"),
			Item ? TEXT("Valid") : TEXT("nullptr"),
			EffectMediator ? TEXT("Valid") : TEXT("nullptr"),
			Fragment ? TEXT("Valid") : TEXT("nullptr"));
		return;
	}

	// Create and send payload to mediator using ItemType as slot tag
	FGameplayTag SlotTag = Item->GetItemManifest().GetItemType();
	if (SlotTag.IsValid())
	{
		FInv_EquipmentPayload Payload = CreatePayload(*Fragment, SlotTag);
		UE_LOG(LogTemp, Log, TEXT("GASEquipmentHandler::OnItemEquippedToSlot: Sending payload for slot %s with %d attribute modifiers, %d ability grants"),
			*SlotTag.ToString(), Payload.AttributeModifiers.Num(), Payload.AbilityGrants.Num());
		EffectMediator->ReceivePayload(Payload);
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("GASEquipmentHandler::OnItemEquippedToSlot: Invalid SlotTag for item %s"),
			*Item->GetName());
	}

	// Process set membership
	ProcessSetMembershipEquip(Item);
}

void UInv_GASEquipmentHandler::OnItemUnequippedFromSlot(UInv_InventoryItem* Item, const FInv_EquipSlotKey& SlotKey, const FInv_EquipmentFragment* Fragment)
{
	if (Item && EffectMediator)
	{
		// Use ItemType as slot tag for payload removal
		FGameplayTag SlotTag = Item->GetItemManifest().GetItemType();
		if (SlotTag.IsValid())
		{
			EffectMediator->RemovePayload(SlotTag);
		}

		// Process set membership before base class
		ProcessSetMembershipUnequip(Item);
	}

	Super::OnItemUnequippedFromSlot(Item, SlotKey, Fragment);
}

FInv_EquipmentPayload UInv_GASEquipmentHandler::CreatePayload(
	const FInv_EquipmentFragment& Fragment,
	const FGameplayTag& SlotTag) const
{
	FInv_EquipmentPayload Payload;
	Payload.SlotTag = SlotTag;
	Payload.EffectCategory = Fragment.GetEffectCategory();

	// If no effect category is set, determine from slot type
	if (!Payload.EffectCategory.IsValid())
	{
		// Default categorization based on equipment type
		FString TagString = SlotTag.ToString();
		if (TagString.Contains(TEXT("Weapon")) || TagString.Contains(TEXT("MainHand")) || TagString.Contains(TEXT("OffHand")))
		{
			Payload.EffectCategory = Inventory::EffectCategory::Weapon;
		}
		else
		{
			Payload.EffectCategory = Inventory::EffectCategory::Armor;
		}
	}

	// Copy modifiers (unwrap from TInstancedStruct)
	for (const TInstancedStruct<FInv_AttributeModifierFragment>& ModStruct : Fragment.GetAttributeModifiers())
	{
		if (const FInv_AttributeModifierFragment* Mod = ModStruct.GetPtr())
		{
			Payload.AttributeModifiers.Add(*Mod);
		}
	}
	Payload.AbilityGrants = Fragment.GetAbilityGrants();

	return Payload;
}

float UInv_GASEquipmentHandler::CalculateFinalAttributeValue(
	const FInv_ItemManifest& Manifest,
	const FInv_AttributeModifierFragment& BaseModifier,
	UAbilitySystemComponent* ASC) const
{
	float Value = BaseModifier.Magnitude;

	// ============================================
	// Attribute Modification Pipeline - TEMPORARILY DISABLED FOR DEBUGGING
	// Order: Base → Level → Quality → Scaling → Socket (Enhancement + Rune)
	// ============================================

	// TODO: Re-enable when fragment crash is fixed
	/*
	// 1. Level modifier (if LevelFragment exists)
	if (const FInv_LevelFragment* LevelFrag = Manifest.GetFragmentOfType<FInv_LevelFragment>())
	{
		int32 ItemLevel = LevelFrag->GetItemLevel();
		if (ItemLevel > 1)
		{
			Value *= (1.0f + (ItemLevel - 1) * 0.02f);
		}
	}

	// 2. Quality modifier (multiplier based on quality grade)
	if (const FInv_QualityFragment* QualityFrag = Manifest.GetFragmentOfType<FInv_QualityFragment>())
	{
		Value *= FInv_QualityFragment::GetQualityMultiplier(QualityFrag->Quality);
	}

	// 3. Scaling (only for ItemAttributeFragment category modifiers)
	if (BaseModifier.ModifierCategory.MatchesTag(FragmentTags::ItemAttributeFragment))
	{
		if (const FInv_ScalingFragment* ScalingFrag = Manifest.GetFragmentOfType<FInv_ScalingFragment>())
		{
			if (ASC && ScalingFrag->SourceAttribute.IsValid())
			{
				float SourceValue = ASC->GetNumericAttribute(ScalingFrag->SourceAttribute);
				Value = ScalingFrag->CalculateScaledValue(Value, SourceValue);
			}
		}
	}

	// 4. Socket bonuses (Enhancement + Rune)
	if (const FInv_SocketFragment* SocketFrag = Manifest.GetFragmentOfType<FInv_SocketFragment>())
	{
		TArray<const FInv_AttributeModifierFragment*> SocketedModifiers = SocketFrag->GetAllSocketedModifiers();
		for (const FInv_AttributeModifierFragment* SocketMod : SocketedModifiers)
		{
			if (SocketMod && SocketMod->Attribute == BaseModifier.Attribute)
			{
				Value += SocketMod->Magnitude;
			}
		}
	}
	*/

	return Value;
}

void UInv_GASEquipmentHandler::ProcessSetMembershipEquip(UInv_InventoryItem* Item)
{
	if (!Item)
	{
		return;
	}

	const FInv_SetMembershipFragment* SetFragment = Item->GetItemManifest().GetFragmentOfType<FInv_SetMembershipFragment>();
	if (!SetFragment)
	{
		return;
	}

	FGameplayTag SetTag = SetFragment->GetSetTag();
	if (!SetTag.IsValid())
	{
		return;
	}

	UpdateSetPieceCount(SetTag, 1);
}

void UInv_GASEquipmentHandler::ProcessSetMembershipUnequip(UInv_InventoryItem* Item)
{
	if (!Item)
	{
		return;
	}

	const FInv_SetMembershipFragment* SetFragment = Item->GetItemManifest().GetFragmentOfType<FInv_SetMembershipFragment>();
	if (!SetFragment)
	{
		return;
	}

	FGameplayTag SetTag = SetFragment->GetSetTag();
	if (!SetTag.IsValid())
	{
		return;
	}

	UpdateSetPieceCount(SetTag, -1);
}

void UInv_GASEquipmentHandler::UpdateSetPieceCount(const FGameplayTag& SetTag, int32 Delta)
{
	// Get or create count
	int32* CountPtr = EquippedSetPieceCounts.Find(SetTag);
	int32 OldCount = CountPtr ? *CountPtr : 0;
	int32 NewCount = FMath::Max(0, OldCount + Delta);

	// Update count
	if (NewCount > 0)
	{
		EquippedSetPieceCounts.Add(SetTag, NewCount);
	}
	else
	{
		EquippedSetPieceCounts.Remove(SetTag);
	}

	// Find set definition to check thresholds
	UInv_SetDefinition* SetDef = nullptr;
	if (TObjectPtr<UInv_SetDefinition>* CachedDef = LoadedSetDefinitions.Find(SetTag))
	{
		SetDef = *CachedDef;
	}
	else
	{
		// We need to find the set definition - this should be cached from when the item was equipped
		return;
	}

	if (!SetDef)
	{
		return;
	}

	// Calculate old and new thresholds
	int32 OldThreshold = SetDef->GetActiveThreshold(OldCount);
	int32 NewThreshold = SetDef->GetActiveThreshold(NewCount);

	// If threshold changed, handle it
	if (OldThreshold != NewThreshold)
	{
		OnSetThresholdChanged(SetDef, OldThreshold, NewThreshold);
	}

	// Update active threshold tracking
	if (NewThreshold > 0)
	{
		ActiveSetThresholds.Add(SetTag, NewThreshold);
	}
	else
	{
		ActiveSetThresholds.Remove(SetTag);
	}
}

void UInv_GASEquipmentHandler::OnSetThresholdChanged(UInv_SetDefinition* SetDef, int32 OldThreshold, int32 NewThreshold)
{
	if (!SetDef || !EffectMediator)
	{
		return;
	}

	FGameplayTag SetTag = SetDef->SetTag;

	// Remove old bonus if any
	if (OldThreshold > 0)
	{
		EffectMediator->RemoveSetBonus(SetTag);
	}

	// Apply new bonus if any
	if (NewThreshold > 0)
	{
		const FInv_SetThresholdBonus* Bonus = SetDef->GetBonusForPieceCount(NewThreshold);
		if (Bonus)
		{
			EffectMediator->ApplySetBonus(SetTag, Bonus->AttributeModifiers, Bonus->AbilityGrants);
		}
	}

	// Broadcast the change
	OnSetBonusChanged.Broadcast(SetDef, OldThreshold, NewThreshold);
}

int32 UInv_GASEquipmentHandler::GetEquippedPieceCount(const FGameplayTag& SetTag) const
{
	const int32* Count = EquippedSetPieceCounts.Find(SetTag);
	return Count ? *Count : 0;
}

bool UInv_GASEquipmentHandler::IsSetThresholdActive(const FGameplayTag& SetTag, int32 Threshold) const
{
	const int32* ActiveThreshold = ActiveSetThresholds.Find(SetTag);
	return ActiveThreshold && *ActiveThreshold >= Threshold;
}

TArray<FGameplayTag> UInv_GASEquipmentHandler::GetActiveSetTags() const
{
	TArray<FGameplayTag> Result;
	EquippedSetPieceCounts.GetKeys(Result);
	return Result;
}
