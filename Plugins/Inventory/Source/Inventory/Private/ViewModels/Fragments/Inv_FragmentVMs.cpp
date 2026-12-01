#include "ViewModels/Fragments/Inv_FragmentVMs.h"
#include "Widgets/Composite/Inv_Leaf_Image.h"
#include "Widgets/Composite/Inv_Leaf_Text.h"
#include "Widgets/Composite/Inv_Leaf_LabeledValue.h"
#include "Widgets/Composite/Inv_Leaf_Timer.h"
#include "Widgets/Composite/Inv_Leaf_AbilityGrant.h"
#include "Items/Fragments/Inv_ItemDynamicFragment.h"
#include "SetBonus/Inv_SetDefinition.h"


// ============================================
// UInv_ImageVM
// ============================================

UInv_ImageVM::UInv_ImageVM()
{
	DefaultLeafClass = UInv_Leaf_Image::StaticClass();
}

void UInv_ImageVM::InitializeFromTexture(
	UTexture2D* Texture,
	const FGameplayTag& InFragmentTag,
	FVector2D InSize,
	int32 InSortPriority)
{
	if (Texture)
	{
		Brush.SetResourceObject(Texture);
		Brush.ImageSize = InSize.IsZero() ? FVector2D(Texture->GetSizeX(), Texture->GetSizeY()) : InSize;
	}

	DesiredSize = InSize;
	FragmentTag = InFragmentTag;
	SortPriority = InSortPriority;

	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(Brush);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(DesiredSize);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetDisplaySize);
}

void UInv_ImageVM::InitializeFromBrush(
	const FSlateBrush& InBrush,
	const FGameplayTag& InFragmentTag,
	int32 InSortPriority)
{
	Brush = InBrush;
	FragmentTag = InFragmentTag;
	SortPriority = InSortPriority;

	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(Brush);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetDisplaySize);
}

FVector2D UInv_ImageVM::GetDisplaySize() const
{
	if (!DesiredSize.IsZero())
	{
		return DesiredSize;
	}

	return Brush.ImageSize;
}


// ============================================
// UInv_TextVM
// ============================================

UInv_TextVM::UInv_TextVM()
{
	DefaultLeafClass = UInv_Leaf_Text::StaticClass();
}

void UInv_TextVM::SetTextData(const FText& InText, EInv_TextStyle InStyle, const FGameplayTag& InFragmentTag, int32 InSortPriority)
{
	Text = InText;
	Style = InStyle;
	FragmentTag = InFragmentTag;
	SortPriority = InSortPriority;

	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(Text);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(Style);
}

void UInv_TextVM::SetTextColor(const FLinearColor& InColor)
{
	TextColor = InColor;
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(TextColor);
}


// ============================================
// UInv_LabeledValueVM
// ============================================

UInv_LabeledValueVM::UInv_LabeledValueVM()
{
	DefaultLeafClass = UInv_Leaf_LabeledValue::StaticClass();
}

void UInv_LabeledValueVM::SetLabeledValueData(
	const FText& InLabel,
	float InValue,
	EInv_ValueFormat InFormat,
	const FGameplayTag& InFragmentTag,
	const FText& InSuffix,
	int32 InSortPriority)
{
	Label = InLabel;
	Value = InValue;
	Format = InFormat;
	Suffix = InSuffix;
	FragmentTag = InFragmentTag;
	SortPriority = InSortPriority;

	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(Label);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(Value);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(Format);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(Suffix);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetFormattedValue);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetValueWithSuffix);
}

FText UInv_LabeledValueVM::GetFormattedValue() const
{
	switch (Format)
	{
	case EInv_ValueFormat::Integer:
		return FText::AsNumber(FMath::RoundToInt(Value));

	case EInv_ValueFormat::Float:
		{
			FNumberFormattingOptions Options;
			Options.MinimumFractionalDigits = 1;
			Options.MaximumFractionalDigits = 1;
			return FText::AsNumber(Value, &Options);
		}

	case EInv_ValueFormat::Percentage:
		{
			FNumberFormattingOptions Options;
			Options.MinimumFractionalDigits = 0;
			Options.MaximumFractionalDigits = 0;
			return FText::Format(NSLOCTEXT("Inventory", "PercentFormat", "{0}%"), FText::AsNumber(Value, &Options));
		}

	case EInv_ValueFormat::PlusMinus:
		{
			FString Sign = Value >= 0 ? TEXT("+") : TEXT("");
			return FText::FromString(FString::Printf(TEXT("%s%d"), *Sign, FMath::RoundToInt(Value)));
		}

	default:
		return FText::AsNumber(FMath::RoundToInt(Value));
	}
}

FText UInv_LabeledValueVM::GetValueWithSuffix() const
{
	FText FormattedValue = GetFormattedValue();

	if (Suffix.IsEmpty())
	{
		return FormattedValue;
	}

	return FText::Format(NSLOCTEXT("Inventory", "ValueWithSuffix", "{0} {1}"), FormattedValue, Suffix);
}

void UInv_LabeledValueVM::SetLabeledValueDataWithAttribute(
	const FText& InLabel,
	float InValue,
	EInv_ValueFormat InFormat,
	const FGameplayTag& InFragmentTag,
	const FGameplayTag& InAttributeTag,
	bool bInHigherIsBetter,
	const FText& InSuffix,
	int32 InSortPriority)
{
	SetLabeledValueData(InLabel, InValue, InFormat, InFragmentTag, InSuffix, InSortPriority);
	AttributeTag = InAttributeTag;
	bHigherIsBetter = bInHigherIsBetter;
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(AttributeTag);
}

void UInv_LabeledValueVM::SetComparison(float EquippedValue)
{
	ComparisonValue = EquippedValue;

	const float Delta = Value - EquippedValue;
	const float Tolerance = 0.001f;

	if (FMath::Abs(Delta) < Tolerance)
	{
		ComparisonResult = EInv_ComparisonResult::Same;
	}
	else if ((Delta > 0 && bHigherIsBetter) || (Delta < 0 && !bHigherIsBetter))
	{
		ComparisonResult = EInv_ComparisonResult::Better;
	}
	else
	{
		ComparisonResult = EInv_ComparisonResult::Worse;
	}

	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(ComparisonValue);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(ComparisonResult);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetComparisonColor);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetComparisonDeltaText);
}

void UInv_LabeledValueVM::ClearComparison()
{
	ComparisonResult = EInv_ComparisonResult::None;
	ComparisonValue = 0.f;

	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(ComparisonValue);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(ComparisonResult);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetComparisonColor);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetComparisonDeltaText);
}

FLinearColor UInv_LabeledValueVM::GetComparisonColor() const
{
	switch (ComparisonResult)
	{
	case EInv_ComparisonResult::Better:
		return FLinearColor(0.2f, 0.8f, 0.2f); // Green
	case EInv_ComparisonResult::Worse:
		return FLinearColor(0.9f, 0.2f, 0.2f); // Red
	case EInv_ComparisonResult::Same:
	case EInv_ComparisonResult::None:
	default:
		return FLinearColor::White; // Neutral
	}
}

FText UInv_LabeledValueVM::GetComparisonDeltaText() const
{
	if (ComparisonResult == EInv_ComparisonResult::None || ComparisonResult == EInv_ComparisonResult::Same)
	{
		return FText::GetEmpty();
	}

	const float Delta = Value - ComparisonValue;
	FString Sign = Delta >= 0 ? TEXT("+") : TEXT("");

	switch (Format)
	{
	case EInv_ValueFormat::Integer:
		return FText::FromString(FString::Printf(TEXT("%s%d"), *Sign, FMath::RoundToInt(Delta)));

	case EInv_ValueFormat::Float:
		{
			FNumberFormattingOptions Options;
			Options.MinimumFractionalDigits = 1;
			Options.MaximumFractionalDigits = 1;
			return FText::FromString(FString::Printf(TEXT("%s%.1f"), *Sign, Delta));
		}

	case EInv_ValueFormat::Percentage:
		return FText::FromString(FString::Printf(TEXT("%s%d%%"), *Sign, FMath::RoundToInt(Delta)));

	default:
		return FText::FromString(FString::Printf(TEXT("%s%d"), *Sign, FMath::RoundToInt(Delta)));
	}
}


// ============================================
// UInv_ModifierContainerVM
// ============================================

UInv_ModifierContainerVM::UInv_ModifierContainerVM()
{
	// No default leaf - this uses a custom container widget
}

void UInv_ModifierContainerVM::SetupContainer(
	const FText& InTitle,
	const FGameplayTag& InFragmentTag,
	bool bInConsumable,
	int32 InSortPriority)
{
	ContainerTitle = InTitle;
	FragmentTag = InFragmentTag;
	bIsConsumable = bInConsumable;
	SortPriority = InSortPriority;

	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(ContainerTitle);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(bIsConsumable);
}

void UInv_ModifierContainerVM::AddModifier(UInv_LabeledValueVM* ModifierVM)
{
	if (ModifierVM)
	{
		ModifierVMs.Add(ModifierVM);
		UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(ModifierVMs);
		UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetModifierCount);
		UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetContainerVisibility);
	}
}

void UInv_ModifierContainerVM::SetComparisonValues(const TArray<UInv_LabeledValueVM*>& EquippedModifiers)
{
	// Match modifiers by AttributeTag and set comparisons
	for (UInv_LabeledValueVM* OurModifier : ModifierVMs)
	{
		if (!OurModifier || !OurModifier->AttributeTag.IsValid())
		{
			continue;
		}

		// Find matching equipped modifier
		for (const UInv_LabeledValueVM* EquippedModifier : EquippedModifiers)
		{
			if (EquippedModifier && EquippedModifier->AttributeTag.MatchesTagExact(OurModifier->AttributeTag))
			{
				OurModifier->SetComparison(EquippedModifier->Value);
				break;
			}
		}
	}
}

void UInv_ModifierContainerVM::ClearComparison()
{
	for (UInv_LabeledValueVM* ModifierVM : ModifierVMs)
	{
		if (ModifierVM)
		{
			ModifierVM->ClearComparison();
		}
	}
}

ESlateVisibility UInv_ModifierContainerVM::GetContainerVisibility() const
{
	return ModifierVMs.Num() > 0 ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed;
}


// ============================================
// UInv_AbilityGrantVM
// ============================================

UInv_AbilityGrantVM::UInv_AbilityGrantVM()
{
	DefaultLeafClass = UInv_Leaf_AbilityGrant::StaticClass();
}

void UInv_AbilityGrantVM::SetAbilityData(
	const FText& InName,
	const FText& InDescription,
	UTexture2D* InIcon,
	float InLevel,
	bool bInPermanent,
	const FGameplayTag& InFragmentTag,
	int32 InSortPriority)
{
	AbilityName = InName;
	AbilityDescription = InDescription;
	AbilityLevel = InLevel;
	bIsPermanent = bInPermanent;
	FragmentTag = InFragmentTag;
	SortPriority = InSortPriority;

	// Setup icon brush
	if (InIcon)
	{
		AbilityIcon.SetResourceObject(InIcon);
		AbilityIcon.ImageSize = FVector2D(InIcon->GetSizeX(), InIcon->GetSizeY());
	}

	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(AbilityName);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(AbilityDescription);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(AbilityIcon);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(AbilityLevel);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(bIsPermanent);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetLevelText);
}

FText UInv_AbilityGrantVM::GetLevelText() const
{
	if (AbilityLevel <= 1.f)
	{
		return FText::GetEmpty();
	}

	// Display as integer if it's a whole number, otherwise show decimal
	const int32 IntLevel = FMath::TruncToInt32(AbilityLevel);
	if (FMath::IsNearlyEqual(AbilityLevel, static_cast<float>(IntLevel)))
	{
		return FText::Format(NSLOCTEXT("Inventory", "AbilityLevel", "Lv. {0}"), FText::AsNumber(IntLevel));
	}

	FNumberFormattingOptions Options;
	Options.MinimumFractionalDigits = 1;
	Options.MaximumFractionalDigits = 1;
	return FText::Format(NSLOCTEXT("Inventory", "AbilityLevelFloat", "Lv. {0}"), FText::AsNumber(AbilityLevel, &Options));
}


// ============================================
// UInv_TimerVM
// ============================================

UInv_TimerVM::UInv_TimerVM()
{
	DefaultLeafClass = UInv_Leaf_Timer::StaticClass();
}

void UInv_TimerVM::RefreshFromTimerFragment(
	float InProgress,
	float InRemainingTime,
	float InTotalTime,
	bool bInPaused,
	bool bInComplete,
	const FText& InLabel)
{
	Progress = InProgress;
	RemainingTime = InRemainingTime;
	TotalTime = InTotalTime;
	bIsPaused = bInPaused;
	bIsComplete = bInComplete;

	if (!InLabel.IsEmpty())
	{
		Label = InLabel;
	}

	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(Progress);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(RemainingTime);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(TotalTime);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(bIsPaused);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(bIsComplete);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(Label);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetFormattedRemainingTime);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetProgressPercent);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetInvertedProgress);
}

void UInv_TimerVM::OnFragmentUpdated(UObject* Fragment)
{
	if (UInv_TimerFragment* TimerFragment = Cast<UInv_TimerFragment>(Fragment))
	{
		RefreshFromTimerFragment(
			TimerFragment->GetProgress(),
			TimerFragment->GetRemainingTime(),
			TimerFragment->GetDuration(),
			!TimerFragment->IsRunning(),
			TimerFragment->GetRemainingTime() <= 0.0f
		);
	}
}

void UInv_TimerVM::HandleFragmentTick()
{
	if (SourceFragment.IsValid())
	{
		OnFragmentUpdated(SourceFragment.Get());
	}
}

FText UInv_TimerVM::GetFormattedRemainingTime() const
{
	const int32 TotalSeconds = FMath::RoundToInt(RemainingTime);
	const int32 Minutes = TotalSeconds / 60;
	const int32 Seconds = TotalSeconds % 60;

	return FText::FromString(FString::Printf(TEXT("%d:%02d"), Minutes, Seconds));
}

FText UInv_TimerVM::GetProgressPercent() const
{
	FNumberFormattingOptions Options;
	Options.MinimumFractionalDigits = 0;
	Options.MaximumFractionalDigits = 0;

	const float Percent = Progress * 100.f;
	return FText::Format(NSLOCTEXT("Inventory", "ProgressPercent", "{0}%"), FText::AsNumber(Percent, &Options));
}

float UInv_TimerVM::GetInvertedProgress() const
{
	return 1.0f - Progress;
}


// ============================================
// UInv_SetMembershipVM
// ============================================

UInv_SetMembershipVM::UInv_SetMembershipVM()
{
	// No default leaf class - set membership is displayed as a composite
}

void UInv_SetMembershipVM::InitFromSetDefinition(
	UInv_SetDefinition* SetDef,
	const FText& InPieceName,
	const FGameplayTag& InFragmentTag,
	int32 InSortPriority)
{
	if (!SetDef)
	{
		return;
	}

	SetDefinitionRef = SetDef;
	SetName = SetDef->SetName;
	SetTag = SetDef->SetTag;
	PieceName = InPieceName;
	TotalPieces = SetDef->GetTotalPieces();
	FragmentTag = InFragmentTag;
	SortPriority = InSortPriority;

	// Build threshold display data
	TArray<int32> Thresholds = SetDef->GetAllThresholds();
	ThresholdTiers.Empty(Thresholds.Num());

	for (int32 Threshold : Thresholds)
	{
		if (const FInv_SetThresholdBonus* Bonus = SetDef->GetBonusForPieceCount(Threshold))
		{
			FInv_SetThresholdDisplayData DisplayData;
			DisplayData.RequiredPieces = Bonus->RequiredPieces;
			DisplayData.BonusDescription = Bonus->BonusDescription;
			DisplayData.bIsActive = (EquippedCount >= Bonus->RequiredPieces);
			ThresholdTiers.Add(DisplayData);
		}
	}

	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(SetName);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(SetTag);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(PieceName);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(TotalPieces);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(ThresholdTiers);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetProgressText);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetProgressRatio);
}

void UInv_SetMembershipVM::UpdateEquippedCount(int32 NewEquippedCount)
{
	EquippedCount = NewEquippedCount;

	// Update active states on all tiers
	for (FInv_SetThresholdDisplayData& Tier : ThresholdTiers)
	{
		Tier.bIsActive = (EquippedCount >= Tier.RequiredPieces);
	}

	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(EquippedCount);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(ThresholdTiers);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetProgressText);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetProgressRatio);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(HasActiveBonus);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetHighestActiveThreshold);
}

FText UInv_SetMembershipVM::GetProgressText() const
{
	return FText::Format(
		NSLOCTEXT("Inventory", "SetProgressFormat", "{0}/{1}"),
		FText::AsNumber(EquippedCount),
		FText::AsNumber(TotalPieces)
	);
}

float UInv_SetMembershipVM::GetProgressRatio() const
{
	if (TotalPieces <= 0)
	{
		return 0.f;
	}
	return static_cast<float>(EquippedCount) / static_cast<float>(TotalPieces);
}

bool UInv_SetMembershipVM::HasActiveBonus() const
{
	for (const FInv_SetThresholdDisplayData& Tier : ThresholdTiers)
	{
		if (Tier.bIsActive)
		{
			return true;
		}
	}
	return false;
}

int32 UInv_SetMembershipVM::GetHighestActiveThreshold() const
{
	int32 Highest = 0;
	for (const FInv_SetThresholdDisplayData& Tier : ThresholdTiers)
	{
		if (Tier.bIsActive && Tier.RequiredPieces > Highest)
		{
			Highest = Tier.RequiredPieces;
		}
	}
	return Highest;
}
