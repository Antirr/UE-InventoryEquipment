#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Abilities/GameplayAbility.h"
#include "Inv_AbilityDefinition.generated.h"

/**
 * Ability Definition Data Asset.
 * Contains display information and the ability class reference.
 * Used by AbilityGrantFragment to show ability info in UI.
 */
UCLASS(BlueprintType)
class INVENTORY_API UInv_AbilityDefinition : public UDataAsset
{
	GENERATED_BODY()

public:
	/** Display name for the ability */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability")
	FText AbilityName;

	/** Ability description text */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability", meta = (MultiLine))
	FText AbilityDescription;

	/** Icon for the ability (displayed in UI) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability")
	TSoftObjectPtr<UTexture2D> AbilityIcon;

	/** The gameplay ability class to grant */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability")
	TSubclassOf<UGameplayAbility> AbilityClass;

	/** Get the loaded ability icon texture */
	UTexture2D* GetAbilityIcon() const { return AbilityIcon.LoadSynchronous(); }
};
