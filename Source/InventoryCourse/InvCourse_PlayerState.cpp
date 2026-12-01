// Copyright Epic Games, Inc. All Rights Reserved.

#include "InvCourse_PlayerState.h"
#include "InvCourse_AttributeSet.h"
#include "AbilitySystemComponent.h"

AInvCourse_PlayerState::AInvCourse_PlayerState()
{
	// Create the Ability System Component
	AbilitySystemComponent = CreateDefaultSubobject<UAbilitySystemComponent>(TEXT("AbilitySystemComponent"));
	AbilitySystemComponent->SetIsReplicated(true);
	AbilitySystemComponent->SetReplicationMode(EGameplayEffectReplicationMode::Mixed);

	// Create and register the attribute set
	AttributeSet = CreateDefaultSubobject<UInvCourse_AttributeSet>(TEXT("AttributeSet"));
}

UAbilitySystemComponent* AInvCourse_PlayerState::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}
