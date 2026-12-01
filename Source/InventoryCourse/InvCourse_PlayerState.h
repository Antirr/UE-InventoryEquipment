// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "AbilitySystemInterface.h"
#include "InvCourse_PlayerState.generated.h"

class UAbilitySystemComponent;
class UInvCourse_AttributeSet;

/**
 * Simple PlayerState with GAS support for testing inventory GAS fragments.
 * Implements IAbilitySystemInterface to provide ASC access.
 */
UCLASS()
class INVENTORYCOURSE_API AInvCourse_PlayerState : public APlayerState, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	AInvCourse_PlayerState();

	// IAbilitySystemInterface
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;

	/** Get the attribute set */
	UFUNCTION(BlueprintPure, Category = "Abilities")
	UInvCourse_AttributeSet* GetAttributeSet() const { return AttributeSet; }

protected:
	/** Ability System Component owned by this PlayerState */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Abilities")
	TObjectPtr<UAbilitySystemComponent> AbilitySystemComponent;

	/** Attribute set for basic stats */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Abilities")
	TObjectPtr<UInvCourse_AttributeSet> AttributeSet;
};
