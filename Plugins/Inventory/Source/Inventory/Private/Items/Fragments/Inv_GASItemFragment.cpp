#include "Items/Fragments/Inv_GASItemFragment.h"
#include "Items/Fragments/Inv_FragmentTags.h"
#include "Items/Manifest/Inv_ItemManifest.h"
#include "Abilities/Inv_AbilityDefinition.h"
#include "SetBonus/Inv_SetDefinition.h"
#include "ViewModels/Inv_ItemVM.h"
#include "ViewModels/Fragments/Inv_FragmentVMs.h"
#include "AbilitySystemComponent.h"
#include "GameplayEffect.h"

// ============================================
// FInv_AttributeModifierFragment
// ============================================

FInv_AttributeModifierFragment::FInv_AttributeModifierFragment()
{
	SetFragmentTag(FragmentTags::AttributeModifierFragment);
}

void FInv_AttributeModifierFragment::Manifest(FInv_ItemManifest& OwningManifest)
{
	FInv_ItemFragment::Manifest(OwningManifest);

	if (bRandomizeOnManifest && MaxMagnitude > MinMagnitude)
	{
		Magnitude = FMath::RandRange(MinMagnitude, MaxMagnitude);
	}
}

FGameplayEffectSpecHandle FInv_AttributeModifierFragment::CreateConsumableSpec(UAbilitySystemComponent* ASC) const
{
	if (!ASC || !Attribute.IsValid())
	{
		return FGameplayEffectSpecHandle();
	}

	// Create a dynamic gameplay effect
	UGameplayEffect* Effect = NewObject<UGameplayEffect>(GetTransientPackage(), NAME_None, RF_Transient);
	Effect->DurationPolicy = DurationType;

	if (DurationType == EGameplayEffectDurationType::HasDuration)
	{
		Effect->DurationMagnitude = FGameplayEffectModifierMagnitude(FScalableFloat(Duration));

		if (Period > 0.f)
		{
			Effect->Period = FScalableFloat(Period);
		}
	}

	// Add the modifier
	FGameplayModifierInfo ModifierInfo;
	ModifierInfo.Attribute = Attribute;
	ModifierInfo.ModifierOp = ModifierOp;

	if (bUseSetByCaller && SetByCallerTag.IsValid())
	{
		// For SetByCaller, create a magnitude backed by the tag
		FSetByCallerFloat SetByCaller;
		SetByCaller.DataTag = SetByCallerTag;
		ModifierInfo.ModifierMagnitude = FGameplayEffectModifierMagnitude(SetByCaller);
	}
	else
	{
		ModifierInfo.ModifierMagnitude = FGameplayEffectModifierMagnitude(FScalableFloat(Magnitude));
	}

	Effect->Modifiers.Add(ModifierInfo);

	// Create the spec using the effect's class
	FGameplayEffectContextHandle ContextHandle = ASC->MakeEffectContext();
	FGameplayEffectSpec* NewSpec = new FGameplayEffectSpec(Effect, ContextHandle, 1.f);
	FGameplayEffectSpecHandle SpecHandle(NewSpec);

	// Set SetByCaller value if needed
	if (bUseSetByCaller && SetByCallerTag.IsValid() && SpecHandle.IsValid())
	{
		SpecHandle.Data->SetSetByCallerMagnitude(SetByCallerTag, Magnitude);
	}

	return SpecHandle;
}

uint32 FInv_AttributeModifierFragment::GetCompactionKey() const
{
	// Combine attribute property pointer hash with modifier operation
	uint32 AttributeHash = Attribute.IsValid() ? GetTypeHash(Attribute.GetUProperty()) : 0;
	return HashCombine(AttributeHash, static_cast<uint32>(ModifierOp));
}

bool FInv_AttributeModifierFragment::CanCompactWith(const FInv_AttributeModifierFragment& Other) const
{
	// Can compact if same attribute and same operation type
	return Attribute == Other.Attribute && ModifierOp == Other.ModifierOp;
}

// ============================================
// FInv_AbilityGrantFragment
// ============================================

FInv_AbilityGrantFragment::FInv_AbilityGrantFragment()
{
	SetFragmentTag(FragmentTags::AbilityGrantFragment);
}

UInv_AbilityDefinition* FInv_AbilityGrantFragment::GetAbilityDefinition() const
{
	return AbilityDefinition.LoadSynchronous();
}

FGameplayAbilitySpecHandle FInv_AbilityGrantFragment::GrantTo(UAbilitySystemComponent* ASC) const
{
	UInv_AbilityDefinition* Definition = GetAbilityDefinition();
	if (!ASC || !Definition || !Definition->AbilityClass)
	{
		return FGameplayAbilitySpecHandle();
	}

	// AbilityLevel is float, but AbilitySpec expects int32 - truncate
	FGameplayAbilitySpec AbilitySpec(Definition->AbilityClass, FMath::TruncToInt32(AbilityLevel));

	// Set input binding if provided
	if (InputTag.IsValid())
	{
		AbilitySpec.GetDynamicSpecSourceTags().AddTag(InputTag);
	}

	return ASC->GiveAbility(AbilitySpec);
}

void FInv_AbilityGrantFragment::RemoveFrom(UAbilitySystemComponent* ASC, const FGameplayAbilitySpecHandle& Handle)
{
	if (ASC && Handle.IsValid())
	{
		ASC->ClearAbility(Handle);
	}
}

void FInv_AbilityGrantFragment::CreateFragmentVM(UInv_ItemVM* ItemVM, UObject* Outer) const
{
	if (!ItemVM || !Outer)
	{
		return;
	}

	UInv_AbilityDefinition* Definition = GetAbilityDefinition();
	if (!Definition)
	{
		return;
	}

	UInv_AbilityGrantVM* AbilityVM = NewObject<UInv_AbilityGrantVM>(Outer);
	AbilityVM->SetAbilityData(
		Definition->AbilityName,
		Definition->AbilityDescription,
		Definition->GetAbilityIcon(),
		AbilityLevel,
		bPermanent,
		GetFragmentTag(),
		SortPriority
	);
	ItemVM->AddFragmentVM(AbilityVM);
}

// ============================================
// FInv_SetMembershipFragment
// ============================================

FInv_SetMembershipFragment::FInv_SetMembershipFragment()
{
	SetFragmentTag(FragmentTags::SetMembershipFragment);
}

FGameplayTag FInv_SetMembershipFragment::GetSetTag() const
{
	if (UInv_SetDefinition* LoadedDef = GetLoadedSetDefinition())
	{
		return LoadedDef->SetTag;
	}
	return FGameplayTag::EmptyTag;
}

UInv_SetDefinition* FInv_SetMembershipFragment::GetLoadedSetDefinition() const
{
	if (SetDefinition.IsNull())
	{
		return nullptr;
	}

	return SetDefinition.LoadSynchronous();
}

void FInv_SetMembershipFragment::CreateFragmentVM(UInv_ItemVM* ItemVM, UObject* Outer) const
{
	if (!ItemVM || !Outer)
	{
		return;
	}

	UInv_SetDefinition* SetDef = GetLoadedSetDefinition();
	if (!SetDef)
	{
		return;
	}

	UInv_SetMembershipVM* SetVM = NewObject<UInv_SetMembershipVM>(Outer);
	SetVM->InitFromSetDefinition(SetDef, PieceName, GetFragmentTag(), SortPriority);
	ItemVM->AddFragmentVM(SetVM);
}

void FInv_SetMembershipFragment::Assimilate(UInv_CompositeBase* Composite) const
{
	// Will be implemented when UI integration is done
}
