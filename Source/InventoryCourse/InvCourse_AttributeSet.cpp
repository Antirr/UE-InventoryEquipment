// Copyright Epic Games, Inc. All Rights Reserved.

#include "InvCourse_AttributeSet.h"
#include "Net/UnrealNetwork.h"

UInvCourse_AttributeSet::UInvCourse_AttributeSet()
{
	// Initialize primary attributes
	InitStrength(10.f);
	InitDexterity(10.f);
	InitIntelligence(10.f);
	InitVitality(10.f);

	// Initialize vital attributes
	InitHealth(100.f);
	InitMaxHealth(100.f);
	InitMana(50.f);
	InitMaxMana(50.f);

	// Initialize combat attributes
	InitPhysicalDamage(0.f);
	InitArmor(0.f);
	InitAttackSpeed(1.f);
	InitCriticalChance(0.05f);
	InitCriticalDamage(1.5f);
}

void UInvCourse_AttributeSet::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	// Primary
	DOREPLIFETIME_CONDITION_NOTIFY(UInvCourse_AttributeSet, Strength, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UInvCourse_AttributeSet, Dexterity, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UInvCourse_AttributeSet, Intelligence, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UInvCourse_AttributeSet, Vitality, COND_None, REPNOTIFY_Always);

	// Vital
	DOREPLIFETIME_CONDITION_NOTIFY(UInvCourse_AttributeSet, Health, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UInvCourse_AttributeSet, MaxHealth, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UInvCourse_AttributeSet, Mana, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UInvCourse_AttributeSet, MaxMana, COND_None, REPNOTIFY_Always);

	// Combat
	DOREPLIFETIME_CONDITION_NOTIFY(UInvCourse_AttributeSet, PhysicalDamage, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UInvCourse_AttributeSet, Armor, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UInvCourse_AttributeSet, AttackSpeed, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UInvCourse_AttributeSet, CriticalChance, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UInvCourse_AttributeSet, CriticalDamage, COND_None, REPNOTIFY_Always);
}

void UInvCourse_AttributeSet::OnRep_Strength(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UInvCourse_AttributeSet, Strength, OldValue);
}

void UInvCourse_AttributeSet::OnRep_Dexterity(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UInvCourse_AttributeSet, Dexterity, OldValue);
}

void UInvCourse_AttributeSet::OnRep_Intelligence(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UInvCourse_AttributeSet, Intelligence, OldValue);
}

void UInvCourse_AttributeSet::OnRep_Vitality(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UInvCourse_AttributeSet, Vitality, OldValue);
}

void UInvCourse_AttributeSet::OnRep_Health(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UInvCourse_AttributeSet, Health, OldValue);
}

void UInvCourse_AttributeSet::OnRep_MaxHealth(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UInvCourse_AttributeSet, MaxHealth, OldValue);
}

void UInvCourse_AttributeSet::OnRep_Mana(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UInvCourse_AttributeSet, Mana, OldValue);
}

void UInvCourse_AttributeSet::OnRep_MaxMana(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UInvCourse_AttributeSet, MaxMana, OldValue);
}

void UInvCourse_AttributeSet::OnRep_PhysicalDamage(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UInvCourse_AttributeSet, PhysicalDamage, OldValue);
}

void UInvCourse_AttributeSet::OnRep_Armor(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UInvCourse_AttributeSet, Armor, OldValue);
}

void UInvCourse_AttributeSet::OnRep_AttackSpeed(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UInvCourse_AttributeSet, AttackSpeed, OldValue);
}

void UInvCourse_AttributeSet::OnRep_CriticalChance(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UInvCourse_AttributeSet, CriticalChance, OldValue);
}

void UInvCourse_AttributeSet::OnRep_CriticalDamage(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UInvCourse_AttributeSet, CriticalDamage, OldValue);
}
