#include "SetBonus/Inv_SetDefinition.h"
#include "Items/Fragments/Inv_ItemFragment.h"

const FInv_SetThresholdBonus* UInv_SetDefinition::GetBonusForPieceCount(int32 Count) const
{
	const FInv_SetThresholdBonus* BestBonus = nullptr;

	for (const FInv_SetThresholdBonus& Bonus : ThresholdBonuses)
	{
		if (Count >= Bonus.RequiredPieces)
		{
			// Take the highest tier that we qualify for
			if (!BestBonus || Bonus.RequiredPieces > BestBonus->RequiredPieces)
			{
				BestBonus = &Bonus;
			}
		}
	}

	return BestBonus;
}

bool UInv_SetDefinition::ContainsItemTag(const FGameplayTag& ItemTag) const
{
	for (const FGameplayTag& MemberTag : MemberItemTags)
	{
		if (ItemTag.MatchesTag(MemberTag))
		{
			return true;
		}
	}
	return false;
}

int32 UInv_SetDefinition::GetActiveThreshold(int32 EquippedCount) const
{
	int32 ActiveThreshold = 0;

	for (const FInv_SetThresholdBonus& Bonus : ThresholdBonuses)
	{
		if (EquippedCount >= Bonus.RequiredPieces && Bonus.RequiredPieces > ActiveThreshold)
		{
			ActiveThreshold = Bonus.RequiredPieces;
		}
	}

	return ActiveThreshold;
}

TArray<int32> UInv_SetDefinition::GetAllThresholds() const
{
	TArray<int32> Thresholds;
	Thresholds.Reserve(ThresholdBonuses.Num());

	for (const FInv_SetThresholdBonus& Bonus : ThresholdBonuses)
	{
		Thresholds.Add(Bonus.RequiredPieces);
	}

	// Sort ascending
	Thresholds.Sort();

	return Thresholds;
}
