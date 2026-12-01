#include "Effects/Inv_EffectMediator.h"
#include "Items/Fragments/Inv_ItemFragment.h"
#include "Items/Inv_ItemTags.h"
#include "Items/Inv_InventoryItem.h"
#include "AbilitySystemComponent.h"
#include "GameplayEffect.h"

// Static member initialization
TMap<FGameplayTag, FGameplayTag> UInv_EffectMediator::SlotToCategoryMap;
bool UInv_EffectMediator::bSlotToCategoryMapInitialized = false;

// ============================================
// FInv_CompactedModifier
// ============================================

uint32 FInv_CompactedModifier::GetKey() const
{
	uint32 AttributeHash = Attribute.IsValid() ? GetTypeHash(Attribute.GetUProperty()) : 0;
	return HashCombine(AttributeHash, static_cast<uint32>(ModifierOp));
}

// ============================================
// UInv_EffectMediator
// ============================================

void UInv_EffectMediator::InitializeSlotToCategoryMap()
{
	if (bSlotToCategoryMapInitialized)
	{
		return;
	}

	// This mapping should be customized based on your equipment slot tags
	// Example mappings (you'll need to define these tags in your project):
	// Equipment.Slot.MainHand -> EffectCategory.Weapon
	// Equipment.Slot.OffHand -> EffectCategory.Weapon
	// Equipment.Slot.Head -> EffectCategory.Armor
	// Equipment.Slot.Chest -> EffectCategory.Armor
	// etc.

	// The actual slot tags will be added by the GASEquipmentComponent
	// when it knows the slot configuration

	bSlotToCategoryMapInitialized = true;
}

void UInv_EffectMediator::Initialize(UAbilitySystemComponent* InASC)
{
	OwningASC = InASC;
	InitializeSlotToCategoryMap();
}

void UInv_EffectMediator::ReceivePayload(const FInv_EquipmentPayload& Payload)
{
	if (!OwningASC.IsValid())
	{
		UE_LOG(LogTemp, Warning, TEXT("EffectMediator::ReceivePayload - No valid ASC"));
		return;
	}

	// Store the payload
	SlotPayloads.Add(Payload.SlotTag, Payload);

	// Update slot to category mapping if not already set
	if (!SlotToCategoryMap.Contains(Payload.SlotTag))
	{
		SlotToCategoryMap.Add(Payload.SlotTag, Payload.EffectCategory);
	}

	// Rebuild the category effect
	RebuildCategoryEffect(Payload.EffectCategory);

	// Grant abilities for this slot
	GrantSlotAbilities(Payload.SlotTag, Payload.AbilityGrants);
}

void UInv_EffectMediator::RemovePayload(const FGameplayTag& SlotTag)
{
	if (!OwningASC.IsValid())
	{
		return;
	}

	// Get category before removing
	FGameplayTag Category = GetCategoryFromSlot(SlotTag);

	// Remove abilities for this slot
	RemoveSlotAbilities(SlotTag);

	// Remove the payload
	SlotPayloads.Remove(SlotTag);

	// Rebuild the category effect (without this slot's modifiers)
	if (Category.IsValid())
	{
		RebuildCategoryEffect(Category);
	}
}

void UInv_EffectMediator::RebuildAllEffects()
{
	if (!OwningASC.IsValid())
	{
		return;
	}

	// Collect all unique categories
	TSet<FGameplayTag> Categories;
	for (const auto& Pair : SlotPayloads)
	{
		Categories.Add(Pair.Value.EffectCategory);
	}

	// Rebuild each category
	for (const FGameplayTag& Category : Categories)
	{
		RebuildCategoryEffect(Category);
	}

	// Re-grant all abilities
	for (const auto& Pair : SlotPayloads)
	{
		GrantSlotAbilities(Pair.Key, Pair.Value.AbilityGrants);
	}
}

void UInv_EffectMediator::ClearAllEffects()
{
	if (!OwningASC.IsValid())
	{
		return;
	}

	UAbilitySystemComponent* ASC = OwningASC.Get();

	// Remove all category effects
	for (auto& Pair : CategoryEffectHandles)
	{
		if (Pair.Value.IsValid())
		{
			ASC->RemoveActiveGameplayEffect(Pair.Value);
		}
	}
	CategoryEffectHandles.Empty();

	// Remove all slot abilities
	for (auto& Pair : SlotAbilityHandles)
	{
		for (const FGameplayAbilitySpecHandle& Handle : Pair.Value)
		{
			if (Handle.IsValid())
			{
				ASC->ClearAbility(Handle);
			}
		}
	}
	SlotAbilityHandles.Empty();

	// Remove all set bonus effects
	for (auto& Pair : SetBonusEffectHandles)
	{
		if (Pair.Value.IsValid())
		{
			ASC->RemoveActiveGameplayEffect(Pair.Value);
		}
	}
	SetBonusEffectHandles.Empty();

	// Remove all set bonus abilities
	for (auto& Pair : SetBonusAbilityHandles)
	{
		for (const FGameplayAbilitySpecHandle& Handle : Pair.Value)
		{
			if (Handle.IsValid())
			{
				ASC->ClearAbility(Handle);
			}
		}
	}
	SetBonusAbilityHandles.Empty();

	SlotPayloads.Empty();
}

void UInv_EffectMediator::ApplySetBonus(
	const FGameplayTag& SetTag,
	const TArray<FInv_AttributeModifierFragment>& Modifiers,
	const TArray<FInv_AbilityGrantFragment>& Abilities)
{
	if (!OwningASC.IsValid() || !SetTag.IsValid())
	{
		return;
	}

	UAbilitySystemComponent* ASC = OwningASC.Get();

	// Remove existing set bonus if any
	if (FActiveGameplayEffectHandle* ExistingHandle = SetBonusEffectHandles.Find(SetTag))
	{
		if (ExistingHandle->IsValid())
		{
			ASC->RemoveActiveGameplayEffect(*ExistingHandle);
		}
	}

	// Remove existing abilities
	if (TArray<FGameplayAbilitySpecHandle>* ExistingAbilities = SetBonusAbilityHandles.Find(SetTag))
	{
		for (const FGameplayAbilitySpecHandle& Handle : *ExistingAbilities)
		{
			if (Handle.IsValid())
			{
				ASC->ClearAbility(Handle);
			}
		}
	}

	// Compact and apply new effect
	if (Modifiers.Num() > 0)
	{
		TArray<FInv_CompactedModifier> Compacted = CompactModifiers(Modifiers);
		if (Compacted.Num() > 0)
		{
			UGameplayEffect* Effect = CreateCompactedEffect(Inventory::EffectCategory::SetBonus, Compacted);
			if (Effect)
			{
				FGameplayEffectContextHandle Context = ASC->MakeEffectContext();
				FGameplayEffectSpec* NewSpec = new FGameplayEffectSpec(Effect, Context, 1.f);
				FGameplayEffectSpecHandle Spec(NewSpec);
				FActiveGameplayEffectHandle Handle = ASC->ApplyGameplayEffectSpecToSelf(*Spec.Data.Get());
				SetBonusEffectHandles.Add(SetTag, Handle);
			}
		}
	}

	// Grant new abilities
	TArray<FGameplayAbilitySpecHandle> NewHandles;
	for (const FInv_AbilityGrantFragment& AbilityGrant : Abilities)
	{
		FGameplayAbilitySpecHandle Handle = AbilityGrant.GrantTo(ASC);
		if (Handle.IsValid())
		{
			NewHandles.Add(Handle);
		}
	}
	SetBonusAbilityHandles.Add(SetTag, NewHandles);
}

void UInv_EffectMediator::RemoveSetBonus(const FGameplayTag& SetTag)
{
	if (!OwningASC.IsValid() || !SetTag.IsValid())
	{
		return;
	}

	UAbilitySystemComponent* ASC = OwningASC.Get();

	// Remove effect
	if (FActiveGameplayEffectHandle* Handle = SetBonusEffectHandles.Find(SetTag))
	{
		if (Handle->IsValid())
		{
			ASC->RemoveActiveGameplayEffect(*Handle);
		}
		SetBonusEffectHandles.Remove(SetTag);
	}

	// Remove abilities
	if (TArray<FGameplayAbilitySpecHandle>* Handles = SetBonusAbilityHandles.Find(SetTag))
	{
		for (const FGameplayAbilitySpecHandle& AbilityHandle : *Handles)
		{
			if (AbilityHandle.IsValid())
			{
				ASC->ClearAbility(AbilityHandle);
			}
		}
		SetBonusAbilityHandles.Remove(SetTag);
	}
}

const FInv_EquipmentPayload* UInv_EffectMediator::GetPayloadForSlot(const FGameplayTag& SlotTag) const
{
	return SlotPayloads.Find(SlotTag);
}

TArray<FInv_CompactedModifier> UInv_EffectMediator::CompactModifiers(const TArray<FInv_AttributeModifierFragment>& Modifiers) const
{
	// Use a map to combine modifiers with same Attribute+Op
	TMap<uint32, FInv_CompactedModifier> CompactionMap;

	for (const FInv_AttributeModifierFragment& Mod : Modifiers)
	{
		if (!Mod.Attribute.IsValid())
		{
			continue;
		}

		uint32 Key = Mod.GetCompactionKey();

		if (FInv_CompactedModifier* Existing = CompactionMap.Find(Key))
		{
			// Add magnitudes together
			Existing->TotalMagnitude += Mod.GetMagnitude();
		}
		else
		{
			// Create new compacted entry
			FInv_CompactedModifier Compacted;
			Compacted.Attribute = Mod.Attribute;
			Compacted.ModifierOp = Mod.ModifierOp;
			Compacted.TotalMagnitude = Mod.GetMagnitude();
			CompactionMap.Add(Key, Compacted);
		}
	}

	// Convert map to array
	TArray<FInv_CompactedModifier> Result;
	CompactionMap.GenerateValueArray(Result);
	return Result;
}

UGameplayEffect* UInv_EffectMediator::CreateCompactedEffect(
	const FGameplayTag& Category,
	const TArray<FInv_CompactedModifier>& Mods) const
{
	if (Mods.Num() == 0)
	{
		return nullptr;
	}

	// Create transient GameplayEffect
	FString EffectName = FString::Printf(TEXT("GE_%s_Compacted"), *Category.ToString());
	UGameplayEffect* Effect = NewObject<UGameplayEffect>(GetTransientPackage(), *EffectName, RF_Transient);

	// Equipment effects are infinite duration
	Effect->DurationPolicy = EGameplayEffectDurationType::Infinite;

	// Add all compacted modifiers
	for (const FInv_CompactedModifier& Mod : Mods)
	{
		FGameplayModifierInfo ModInfo;
		ModInfo.Attribute = Mod.Attribute;
		ModInfo.ModifierOp = Mod.ModifierOp;
		ModInfo.ModifierMagnitude = FGameplayEffectModifierMagnitude(FScalableFloat(Mod.TotalMagnitude));

		Effect->Modifiers.Add(ModInfo);
	}

	return Effect;
}

void UInv_EffectMediator::RebuildCategoryEffect(const FGameplayTag& Category)
{
	if (!OwningASC.IsValid() || !Category.IsValid())
	{
		return;
	}

	UAbilitySystemComponent* ASC = OwningASC.Get();

	// Remove existing category effect
	if (FActiveGameplayEffectHandle* ExistingHandle = CategoryEffectHandles.Find(Category))
	{
		if (ExistingHandle->IsValid())
		{
			ASC->RemoveActiveGameplayEffect(*ExistingHandle);
		}
		CategoryEffectHandles.Remove(Category);
	}

	// Collect all modifiers from slots in this category
	TArray<FInv_AttributeModifierFragment> AllModifiers;
	for (const auto& Pair : SlotPayloads)
	{
		if (Pair.Value.EffectCategory.MatchesTagExact(Category))
		{
			AllModifiers.Append(Pair.Value.AttributeModifiers);
		}
	}

	// If no modifiers, we're done
	if (AllModifiers.Num() == 0)
	{
		return;
	}

	// Compact the modifiers
	TArray<FInv_CompactedModifier> Compacted = CompactModifiers(AllModifiers);

	// Create and apply the effect
	UGameplayEffect* Effect = CreateCompactedEffect(Category, Compacted);
	if (Effect)
	{
		FGameplayEffectContextHandle Context = ASC->MakeEffectContext();
		FGameplayEffectSpec* NewSpec = new FGameplayEffectSpec(Effect, Context, 1.f);
		FGameplayEffectSpecHandle Spec(NewSpec);
		FActiveGameplayEffectHandle Handle = ASC->ApplyGameplayEffectSpecToSelf(*Spec.Data.Get());
		CategoryEffectHandles.Add(Category, Handle);
	}
}

FGameplayTag UInv_EffectMediator::GetCategoryFromSlot(const FGameplayTag& SlotTag) const
{
	if (const FGameplayTag* Category = SlotToCategoryMap.Find(SlotTag))
	{
		return *Category;
	}

	// Fallback: check stored payloads
	if (const FInv_EquipmentPayload* Payload = SlotPayloads.Find(SlotTag))
	{
		return Payload->EffectCategory;
	}

	return FGameplayTag::EmptyTag;
}

void UInv_EffectMediator::GrantSlotAbilities(const FGameplayTag& SlotTag, const TArray<FInv_AbilityGrantFragment>& Abilities)
{
	if (!OwningASC.IsValid())
	{
		return;
	}

	UAbilitySystemComponent* ASC = OwningASC.Get();

	// Remove existing abilities for this slot first
	RemoveSlotAbilities(SlotTag);

	// Grant new abilities
	TArray<FGameplayAbilitySpecHandle> NewHandles;
	for (const FInv_AbilityGrantFragment& AbilityGrant : Abilities)
	{
		FGameplayAbilitySpecHandle Handle = AbilityGrant.GrantTo(ASC);
		if (Handle.IsValid())
		{
			NewHandles.Add(Handle);
		}
	}

	if (NewHandles.Num() > 0)
	{
		SlotAbilityHandles.Add(SlotTag, NewHandles);
	}
}

void UInv_EffectMediator::RemoveSlotAbilities(const FGameplayTag& SlotTag)
{
	if (!OwningASC.IsValid())
	{
		return;
	}

	UAbilitySystemComponent* ASC = OwningASC.Get();

	if (TArray<FGameplayAbilitySpecHandle>* Handles = SlotAbilityHandles.Find(SlotTag))
	{
		for (const FGameplayAbilitySpecHandle& Handle : *Handles)
		{
			if (Handle.IsValid())
			{
				ASC->ClearAbility(Handle);
			}
		}
		SlotAbilityHandles.Remove(SlotTag);
	}
}

// ============================================
// Consumable Effect Management
// ============================================

bool UInv_EffectMediator::ApplyConsumableEffect(
	const TArray<FInv_AttributeModifierFragment>& Modifiers,
	const TArray<FInv_AbilityGrantFragment>& Abilities)
{
	if (!OwningASC.IsValid())
	{
		UE_LOG(LogTemp, Warning, TEXT("EffectMediator::ApplyConsumableEffect - No valid ASC"));
		return false;
	}

	UAbilitySystemComponent* ASC = OwningASC.Get();
	bool bAppliedAny = false;

	// Group modifiers by duration type for efficient effect creation
	TArray<FInv_AttributeModifierFragment> InstantModifiers;
	TMap<float, TArray<FInv_AttributeModifierFragment>> TimedModifiersByDuration;

	for (const FInv_AttributeModifierFragment& Mod : Modifiers)
	{
		if (!Mod.Attribute.IsValid())
		{
			continue;
		}

		switch (Mod.DurationType)
		{
		case EGameplayEffectDurationType::Instant:
			InstantModifiers.Add(Mod);
			break;
		case EGameplayEffectDurationType::HasDuration:
			TimedModifiersByDuration.FindOrAdd(Mod.Duration).Add(Mod);
			break;
		case EGameplayEffectDurationType::Infinite:
			// Infinite not typical for consumables, but treat as instant for base value change
			InstantModifiers.Add(Mod);
			break;
		}
	}

	// Apply instant modifiers
	if (InstantModifiers.Num() > 0)
	{
		TArray<FInv_CompactedModifier> Compacted = CompactModifiers(InstantModifiers);
		if (Compacted.Num() > 0)
		{
			UGameplayEffect* Effect = NewObject<UGameplayEffect>(GetTransientPackage(), TEXT("GE_Consumable_Instant"), RF_Transient);
			Effect->DurationPolicy = EGameplayEffectDurationType::Instant;

			for (const FInv_CompactedModifier& Mod : Compacted)
			{
				FGameplayModifierInfo ModInfo;
				ModInfo.Attribute = Mod.Attribute;
				ModInfo.ModifierOp = Mod.ModifierOp;
				ModInfo.ModifierMagnitude = FGameplayEffectModifierMagnitude(FScalableFloat(Mod.TotalMagnitude));
				Effect->Modifiers.Add(ModInfo);
			}

			FGameplayEffectContextHandle Context = ASC->MakeEffectContext();
			FGameplayEffectSpec* NewSpec = new FGameplayEffectSpec(Effect, Context, 1.f);
			FGameplayEffectSpecHandle Spec(NewSpec);
			ASC->ApplyGameplayEffectSpecToSelf(*Spec.Data.Get());
			bAppliedAny = true;
		}
	}

	// Apply timed modifiers grouped by duration
	for (const auto& Pair : TimedModifiersByDuration)
	{
		float Duration = Pair.Key;
		TArray<FInv_CompactedModifier> Compacted = CompactModifiers(Pair.Value);

		if (Compacted.Num() > 0)
		{
			FString EffectName = FString::Printf(TEXT("GE_Consumable_Timed_%.1fs"), Duration);
			UGameplayEffect* Effect = NewObject<UGameplayEffect>(GetTransientPackage(), *EffectName, RF_Transient);
			Effect->DurationPolicy = EGameplayEffectDurationType::HasDuration;
			Effect->DurationMagnitude = FGameplayEffectModifierMagnitude(FScalableFloat(Duration));

			// Check for period from any modifier in this group
			for (const FInv_AttributeModifierFragment& Mod : Pair.Value)
			{
				if (Mod.Period > 0.f)
				{
					Effect->Period = FScalableFloat(Mod.Period);
					break;
				}
			}

			for (const FInv_CompactedModifier& Mod : Compacted)
			{
				FGameplayModifierInfo ModInfo;
				ModInfo.Attribute = Mod.Attribute;
				ModInfo.ModifierOp = Mod.ModifierOp;
				ModInfo.ModifierMagnitude = FGameplayEffectModifierMagnitude(FScalableFloat(Mod.TotalMagnitude));
				Effect->Modifiers.Add(ModInfo);
			}

			FGameplayEffectContextHandle Context = ASC->MakeEffectContext();
			FGameplayEffectSpec* NewSpec = new FGameplayEffectSpec(Effect, Context, 1.f);
			FGameplayEffectSpecHandle Spec(NewSpec);
			ASC->ApplyGameplayEffectSpecToSelf(*Spec.Data.Get());
			bAppliedAny = true;
		}
	}

	// Grant abilities (permanent by default, or check bPermanent flag)
	for (const FInv_AbilityGrantFragment& AbilityGrant : Abilities)
	{
		FGameplayAbilitySpecHandle Handle = AbilityGrant.GrantTo(ASC);
		if (Handle.IsValid())
		{
			bAppliedAny = true;
		}
	}

	return bAppliedAny;
}
