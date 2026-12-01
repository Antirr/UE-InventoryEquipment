#include "Items/Fragments/Inv_ItemFragment.h"

#include "Curves/CurveFloat.h"
#include "EquipmentManagement/EquipActor/Inv_EquipActor.h"
#include "Items/Inv_InventoryItem.h"
#include "Items/Manifest/Inv_ItemManifest.h"
#include "Items/Actors/Inv_ItemWorldActor.h"
#include "ViewModels/Inv_ItemVM.h"
#include "ViewModels/Fragments/Inv_FragmentVMs.h"
#include "Widgets/Composite/Inv_CompositeBase.h"
#include "Widgets/Composite/Inv_Leaf_Image.h"
#include "Widgets/Composite/Inv_Leaf_LabeledValue.h"
#include "Widgets/Composite/Inv_Leaf_Text.h"
#include "Settings/Inv_DeveloperSettings.h"

void FInv_InventoryItemFragment::Assimilate(UInv_CompositeBase* Composite) const
{
	if (!MatchesWidgetTag(Composite)) return;
	Composite->Expand();
}

bool FInv_InventoryItemFragment::MatchesWidgetTag(const UInv_CompositeBase* Composite) const
{
	return Composite->GetFragmentTag().MatchesTagExact(GetFragmentTag());
}

void FInv_ImageFragment::Assimilate(UInv_CompositeBase* Composite) const
{
	FInv_InventoryItemFragment::Assimilate(Composite);
	if (!MatchesWidgetTag(Composite)) return;

	UInv_Leaf_Image* Image = Cast<UInv_Leaf_Image>(Composite);
	if (!IsValid(Image)) return;

	Image->SetImage(Icon);
	Image->SetBoxSize(IconDimensions);
	Image->SetImageSize(IconDimensions);
}

void FInv_ImageFragment::CreateFragmentVM(UInv_ItemVM* ItemVM, UObject* Outer) const
{
	if (!ItemVM || !Outer || !Icon)
	{
		return;
	}

	UInv_ImageVM* ImageVM = NewObject<UInv_ImageVM>(Outer);
	ImageVM->InitializeFromTexture(Icon, GetFragmentTag(), IconDimensions, SortPriority);
	ItemVM->AddFragmentVM(ImageVM);
}

void FInv_TextFragment::Assimilate(UInv_CompositeBase* Composite) const
{
	FInv_InventoryItemFragment::Assimilate(Composite);
	if (!MatchesWidgetTag(Composite)) return;

	UInv_Leaf_Text* LeafText = Cast<UInv_Leaf_Text>(Composite);
	if (!IsValid(LeafText)) return;

	LeafText->SetText(FragmentText);
}

void FInv_TextFragment::CreateFragmentVM(UInv_ItemVM* ItemVM, UObject* Outer) const
{
	if (!ItemVM || !Outer || FragmentText.IsEmpty())
	{
		return;
	}

	// Use explicit TextStyle if set (non-zero), otherwise default
	EInv_TextStyle Style = (TextStyle != 0)
		? static_cast<EInv_TextStyle>(TextStyle)
		: EInv_TextStyle::Default;

	UInv_TextVM* TextVM = NewObject<UInv_TextVM>(Outer);
	TextVM->SetTextData(FragmentText, Style, GetFragmentTag(), SortPriority);
	ItemVM->AddFragmentVM(TextVM);
}

void FInv_LabeledNumberFragment::Manifest(FInv_ItemManifest& OwningManifest)
{
	FInv_InventoryItemFragment::Manifest(OwningManifest);

	if (bRandomizeOnManifest)
	{
		Value = FMath::FRandRange(Min, Max);
	}
	bRandomizeOnManifest = false;
}

void FInv_LabeledNumberFragment::Assimilate(UInv_CompositeBase* Composite) const
{
	FInv_InventoryItemFragment::Assimilate(Composite);
	if (!MatchesWidgetTag(Composite)) return;

	UInv_Leaf_LabeledValue* LabeledValue = Cast<UInv_Leaf_LabeledValue>(Composite);
	if (!IsValid(LabeledValue)) return;

	LabeledValue->SetText_Label(Text_Label, bCollapseLabel);

	FNumberFormattingOptions ValueOptions;
	ValueOptions.MinimumFractionalDigits = MaxFractionalDigits;
	ValueOptions.MaximumFractionalDigits = MaxFractionalDigits;

	LabeledValue->SetText_Value(FText::AsNumber(Value, &ValueOptions), bCollapseValue);
}

void FInv_LabeledNumberFragment::CreateFragmentVM(UInv_ItemVM* ItemVM, UObject* Outer) const
{
	if (!ItemVM || !Outer)
	{
		return;
	}

	UInv_LabeledValueVM* LabeledVM = NewObject<UInv_LabeledValueVM>(Outer);
	LabeledVM->SetLabeledValueData(
		Text_Label,
		Value,
		static_cast<EInv_ValueFormat>(ValueFormat),
		GetFragmentTag(),
		Suffix,
		SortPriority
	);
	ItemVM->AddFragmentVM(LabeledVM);
}

void FInv_ConsumableFragment::OnConsume(APlayerController* PC)
{
	// New GAS-based modifiers are applied via the InventoryComponent using ASC
	// The actual effect application is delegated to the component that has access to ASC

	// Legacy support for deprecated modifiers
	for (auto& Modifier : ConsumeModifiers_DEPRECATED)
	{
		auto& ModRef = Modifier.GetMutable();
		ModRef.OnConsume(PC);
	}
}

void FInv_ConsumableFragment::Manifest(FInv_ItemManifest& OwningManifest)
{
	FInv_InventoryItemFragment::Manifest(OwningManifest);

	// Manifest new GAS fragments (supports Static and Dynamic attribute modifiers)
	for (TInstancedStruct<FInv_AttributeModifierFragment>& ModStruct : AttributeModifiers)
	{
		if (FInv_AttributeModifierFragment* Modifier = ModStruct.GetMutablePtr())
		{
			Modifier->Manifest(OwningManifest);
		}
	}

	// Legacy support
	for (auto& Modifier : ConsumeModifiers_DEPRECATED)
	{
		auto& ModRef = Modifier.GetMutable();
		ModRef.Manifest(OwningManifest);
	}
}

void FInv_ConsumableFragment::Assimilate(UInv_CompositeBase* Composite) const
{
	FInv_InventoryItemFragment::Assimilate(Composite);

	// Legacy support
	for (const auto& Modifier : ConsumeModifiers_DEPRECATED)
	{
		const auto& ModRef = Modifier.Get();
		ModRef.Assimilate(Composite);
	}
}

void FInv_ConsumableFragment::CreateFragmentVM(UInv_ItemVM* ItemVM, UObject* Outer) const
{
	if (!ItemVM || !Outer)
	{
		return;
	}

	// Create VMs for each attribute modifier - add directly to ItemVM so FragmentContainers can display them
	int32 ModifierPriority = 100; // Start priority for modifiers
	for (const TInstancedStruct<FInv_AttributeModifierFragment>& ModStruct : AttributeModifiers)
	{
		if (const FInv_AttributeModifierFragment* Modifier = ModStruct.GetPtr())
		{
			UInv_LabeledValueVM* ModifierVM = NewObject<UInv_LabeledValueVM>(Outer);

			// Determine value format based on modifier operation
			EInv_ValueFormat ValueFormat = EInv_ValueFormat::PlusMinus;
			if (Modifier->ModifierOp == EGameplayModOp::MultiplyAdditive ||
				Modifier->ModifierOp == EGameplayModOp::DivideAdditive)
			{
				ValueFormat = EInv_ValueFormat::Percentage;
			}

			// Get attribute name from the attribute
			FText AttributeLabel = FText::FromString(Modifier->Attribute.GetName());

			// Create GameplayTag from attribute for comparison matching
			FGameplayTag AttributeTag = FGameplayTag::RequestGameplayTag(
				FName(*FString::Printf(TEXT("Attribute.%s"), *Modifier->Attribute.GetName())),
				false
			);

			// Use AttributeModifierFragment tag so FragmentContainers with that tag display these
			ModifierVM->SetLabeledValueDataWithAttribute(
				AttributeLabel,
				Modifier->Magnitude,
				ValueFormat,
				FragmentTags::AttributeModifierFragment, // Use AttributeModifierFragment tag for container matching
				AttributeTag,
				true, // bHigherIsBetter (most modifiers are buffs)
				FText::GetEmpty(),
				ModifierPriority++
			);

			// Add directly to ItemVM so FragmentContainer can find and display it
			ItemVM->AddFragmentVM(ModifierVM);
		}
	}

	// Create VMs for ability grants - delegate to each fragment's CreateFragmentVM
	for (const FInv_AbilityGrantFragment& AbilityGrant : AbilityGrants)
	{
		AbilityGrant.CreateFragmentVM(ItemVM, Outer);
	}
}

void FInv_GameplayEffectFragment::OnConsume(APlayerController* PC)
{
	UE_LOG(LogTemp, Error, TEXT("Health Potion Consumed! Healing with: %f"), GetValue());
	//GEditor->AddOnScreenDebugMessage(-1, 5.f, FColor::Blue, FString::Printf(TEXT("Health Potion Consumed! Healing with: %f"), HealAmount));
}

void FInv_GiveAbilityFragment::OnConsume(APlayerController* PC)
{
	UE_LOG(LogTemp, Error, TEXT("Gained Item Ability: %p"), &AbilityTag);
}

void FInv_EquipmentFragment::OnEquip(APlayerController* PC)
{
	if (bEquipped) return;
	bEquipped = true;

	// New GAS-based modifiers are applied via GASEquipmentComponent using EffectMediator
	// The actual effect application is delegated to the component that has access to ASC

	// Legacy support
	for (auto& Modifier : EquipModifiers_DEPRECATED)
	{
		auto& ModRef = Modifier.GetMutable();
		ModRef.OnEquip(PC);
	}
}

void FInv_EquipmentFragment::OnUnequip(APlayerController* PC)
{
	if (!bEquipped) return;
	bEquipped = false;

	// New GAS-based modifiers are removed via GASEquipmentComponent using EffectMediator
	// The actual effect removal is delegated to the component

	// Legacy support
	for (auto& Modifier : EquipModifiers_DEPRECATED)
	{
		auto& ModRef = Modifier.GetMutable();
		ModRef.OnUnequip(PC);
	}
}

void FInv_EquipmentFragment::Assimilate(UInv_CompositeBase* Composite) const
{
	FInv_InventoryItemFragment::Assimilate(Composite);

	// Legacy support
	for (const auto& Modifier : EquipModifiers_DEPRECATED)
	{
		const auto& ModRef = Modifier.Get();
		ModRef.Assimilate(Composite);
	}
}

void FInv_EquipmentFragment::CreateFragmentVM(UInv_ItemVM* ItemVM, UObject* Outer) const
{
	if (!ItemVM || !Outer)
	{
		return;
	}

	// Create VMs for each attribute modifier - add directly to ItemVM so FragmentContainers can display them
	int32 ModifierPriority = 100; // Start priority for modifiers
	for (const TInstancedStruct<FInv_AttributeModifierFragment>& ModStruct : AttributeModifiers)
	{
		if (const FInv_AttributeModifierFragment* Modifier = ModStruct.GetPtr())
		{
			UInv_LabeledValueVM* ModifierVM = NewObject<UInv_LabeledValueVM>(Outer);

			// Determine value format based on modifier operation
			EInv_ValueFormat ValueFormat = EInv_ValueFormat::PlusMinus;
			if (Modifier->ModifierOp == EGameplayModOp::MultiplyAdditive ||
				Modifier->ModifierOp == EGameplayModOp::DivideAdditive)
			{
				ValueFormat = EInv_ValueFormat::Percentage;
			}

			// Get attribute name from the attribute
			FText AttributeLabel = FText::FromString(Modifier->Attribute.GetName());

			// Create GameplayTag from attribute for comparison matching
			FGameplayTag AttributeTag = FGameplayTag::RequestGameplayTag(
				FName(*FString::Printf(TEXT("Attribute.%s"), *Modifier->Attribute.GetName())),
				false
			);

			// Use AttributeModifierFragment tag so FragmentContainers with that tag display these
			ModifierVM->SetLabeledValueDataWithAttribute(
				AttributeLabel,
				Modifier->Magnitude,
				ValueFormat,
				FragmentTags::AttributeModifierFragment, // Use AttributeModifierFragment tag for container matching
				AttributeTag,
				true, // bHigherIsBetter
				FText::GetEmpty(),
				ModifierPriority++
			);

			// Add directly to ItemVM so FragmentContainer can find and display it
			ItemVM->AddFragmentVM(ModifierVM);
		}
	}

	// Create VMs for ability grants - delegate to each fragment's CreateFragmentVM
	for (const FInv_AbilityGrantFragment& AbilityGrant : AbilityGrants)
	{
		AbilityGrant.CreateFragmentVM(ItemVM, Outer);
	}
}

void FInv_EquipmentFragment::Manifest(FInv_ItemManifest& OwningManifest)
{
	FInv_InventoryItemFragment::Manifest(OwningManifest);

	// Manifest new GAS fragments (supports Static and Dynamic attribute modifiers)
	for (TInstancedStruct<FInv_AttributeModifierFragment>& ModStruct : AttributeModifiers)
	{
		if (FInv_AttributeModifierFragment* Modifier = ModStruct.GetMutablePtr())
		{
			Modifier->Manifest(OwningManifest);
		}
	}

	// Legacy support
	for (auto& Modifier : EquipModifiers_DEPRECATED)
	{
		auto& ModRef = Modifier.GetMutable();
		ModRef.Manifest(OwningManifest);
	}
}

AInv_EquipActor* FInv_EquipmentFragment::SpawnAttachedActor(USkeletalMeshComponent* AttachMesh) const
{
	if (!IsValid(EquipActorClass) || !IsValid(AttachMesh)) return nullptr;

	AInv_EquipActor* SpawnedActor = AttachMesh->GetWorld()->SpawnActor<AInv_EquipActor>(EquipActorClass);
	SpawnedActor->AttachToComponent(AttachMesh, FAttachmentTransformRules::SnapToTargetNotIncludingScale, SocketAttachPoint);
	
	return SpawnedActor;
}

void FInv_EquipmentFragment::DestroyAttachedActor() const
{
	if (EquipActor.IsValid())
	{
		EquipActor->Destroy();
	}
}

void FInv_EquipmentFragment::SetEquippedActor(AInv_EquipActor* EquippedActor)
{
	EquipActor = EquippedActor;
}

void FInv_EquipmentFragment::SetEquippedSlot(const FInv_EquipSlotKey& SlotKey)
{
	EquippedSlotKey = SlotKey;
}

void FInv_EquipmentFragment::ClearEquippedSlot()
{
	EquippedSlotKey = FInv_EquipSlotKey();
}

void FInv_StrengthModifierFragment::OnEquip(APlayerController* PC)
{
	FInv_EquipModifierFragment::OnEquip(PC);
	UE_LOG(LogTemp, Error, TEXT("Equipped with value: %f"), GetValue());
}

void FInv_StrengthModifierFragment::OnUnequip(APlayerController* PC)
{
	FInv_EquipModifierFragment::OnUnequip(PC);
	UE_LOG(LogTemp, Error, TEXT("Unequipped with value: %f"), GetValue());
}

void FInv_MeshFragment::Manifest(FInv_ItemManifest& OwningManifest)
{
	FInv_ItemFragment::Manifest(OwningManifest);

	// Set the pickup actor class based on mesh type
	const UInv_DeveloperSettings* Settings = UInv_DeveloperSettings::Get();
	if (!Settings) return;

	if (UsesSkeletalMesh())
	{
		OwningManifest.SetPickupActorClass(Settings->SkeletalPickupActorClass);
	}
	else if (UsesStaticMesh())
	{
		OwningManifest.SetPickupActorClass(Settings->StaticPickupActorClass);
	}
}

// ============================================
// Item Progression Fragment Implementations
// ============================================

// ============================================
// Quality Fragment Implementation
// ============================================

float FInv_QualityFragment::GetQualityMultiplier() const
{
	if (const UInv_DeveloperSettings* Settings = UInv_DeveloperSettings::Get())
	{
		return Settings->GetQualityMultiplier(static_cast<uint8>(Quality));
	}
	return 1.0f;
}

FText FInv_QualityFragment::GetQualityDisplayText() const
{
	return GetQualityDisplayText(Quality);
}

FText FInv_QualityFragment::GetQualityDisplayText(EInv_ItemQuality InQuality)
{
	switch (InQuality)
	{
	case EInv_ItemQuality::Poor:        return NSLOCTEXT("Quality", "Poor", "Poor");
	case EInv_ItemQuality::Normal:      return NSLOCTEXT("Quality", "Normal", "Normal");
	case EInv_ItemQuality::Fine:        return NSLOCTEXT("Quality", "Fine", "Fine");
	case EInv_ItemQuality::Superior:    return NSLOCTEXT("Quality", "Superior", "Superior");
	case EInv_ItemQuality::Exceptional: return NSLOCTEXT("Quality", "Exceptional", "Exceptional");
	case EInv_ItemQuality::Masterwork:  return NSLOCTEXT("Quality", "Masterwork", "Masterwork");
	case EInv_ItemQuality::Perfect:     return NSLOCTEXT("Quality", "Perfect", "Perfect");
	default:                            return NSLOCTEXT("Quality", "Unknown", "Unknown");
	}
}

void FInv_QualityFragment::Manifest(FInv_ItemManifest& OwningManifest)
{
	FInv_InventoryItemFragment::Manifest(OwningManifest);

	if (bRandomizeOnManifest)
	{
		int32 Min = static_cast<int32>(MinQuality);
		int32 Max = static_cast<int32>(MaxQuality);
		if (Max >= Min)
		{
			Quality = static_cast<EInv_ItemQuality>(FMath::RandRange(Min, Max));
		}
	}
}

void FInv_QualityFragment::CreateFragmentVM(UInv_ItemVM* ItemVM, UObject* Outer) const
{
	if (!ItemVM || !Outer)
	{
		return;
	}

	FText DisplayText;

	switch (DisplayFormat)
	{
	case EInv_TextDisplayFormat::LabeledText:
		DisplayText = FText::Format(
			NSLOCTEXT("Quality", "LabeledText", "Quality: {0}"),
			GetQualityDisplayText()
		);
		break;

	case EInv_TextDisplayFormat::TextOnly:
		DisplayText = GetQualityDisplayText();
		break;

	case EInv_TextDisplayFormat::LabeledPercentage:
		{
			FNumberFormattingOptions Options;
			Options.MaximumFractionalDigits = 0;
			DisplayText = FText::Format(
				NSLOCTEXT("Quality", "LabeledPercent", "Quality: {0}%"),
				FText::AsNumber(GetQualityMultiplier() * 100.f, &Options)
			);
		}
		break;

	case EInv_TextDisplayFormat::PercentageOnly:
		{
			FNumberFormattingOptions Options;
			Options.MaximumFractionalDigits = 0;
			DisplayText = FText::Format(
				NSLOCTEXT("Quality", "PercentOnly", "{0}%"),
				FText::AsNumber(GetQualityMultiplier() * 100.f, &Options)
			);
		}
		break;
	}

	UInv_TextVM* QualityVM = NewObject<UInv_TextVM>(Outer);
	QualityVM->SetTextData(
		DisplayText,
		EInv_TextStyle::Default,
		GetFragmentTag(),
		SortPriority
	);
	ItemVM->AddFragmentVM(QualityVM);
}

// ============================================
// Rarity Fragment Implementation
// ============================================

FLinearColor FInv_RarityFragment::GetRarityColor() const
{
	if (const UInv_DeveloperSettings* Settings = UInv_DeveloperSettings::Get())
	{
		return Settings->GetRarityColor(RarityTag);
	}
	return FLinearColor::White;
}

float FInv_RarityFragment::GetRarityMultiplier() const
{
	if (const UInv_DeveloperSettings* Settings = UInv_DeveloperSettings::Get())
	{
		return Settings->GetRarityMultiplier(RarityTag);
	}
	return 1.0f;
}

FText FInv_RarityFragment::GetRarityDisplayText() const
{
	if (!RarityTag.IsValid())
	{
		return FText::GetEmpty();
	}

	// Extract the last part of the tag name (e.g., "Inventory.Rarity.Rare" -> "Rare")
	FString TagString = RarityTag.ToString();
	int32 LastDotIndex;
	if (TagString.FindLastChar('.', LastDotIndex))
	{
		return FText::FromString(TagString.RightChop(LastDotIndex + 1));
	}
	return FText::FromString(TagString);
}

void FInv_RarityFragment::Manifest(FInv_ItemManifest& OwningManifest)
{
	FInv_InventoryItemFragment::Manifest(OwningManifest);

	if (bRandomizeOnManifest && RandomWeights.Num() > 0)
	{
		// Calculate total weight
		float TotalWeight = 0.f;
		for (const auto& Pair : RandomWeights)
		{
			TotalWeight += FMath::Max(0.f, Pair.Value);
		}

		if (TotalWeight > 0.f)
		{
			// Weighted random selection
			float Roll = FMath::FRand() * TotalWeight;
			float AccumulatedWeight = 0.f;

			for (const auto& Pair : RandomWeights)
			{
				AccumulatedWeight += FMath::Max(0.f, Pair.Value);
				if (Roll <= AccumulatedWeight)
				{
					RarityTag = Pair.Key;
					break;
				}
			}
		}
	}
}

void FInv_RarityFragment::CreateFragmentVM(UInv_ItemVM* ItemVM, UObject* Outer) const
{
	if (!ItemVM || !Outer || !RarityTag.IsValid())
	{
		return;
	}

	UInv_TextVM* RarityVM = NewObject<UInv_TextVM>(Outer);
	RarityVM->SetTextData(
		GetRarityDisplayText(),
		EInv_TextStyle::Subtitle,
		GetFragmentTag(),
		SortPriority
	);
	RarityVM->SetTextColor(GetRarityColor());
	ItemVM->AddFragmentVM(RarityVM);
}

// ============================================
// Scaling Fragment Implementation
// ============================================

float FInv_ScalingFragment::GetGradeMultiplier(EInv_ScalingGrade Grade)
{
	if (const UInv_DeveloperSettings* Settings = UInv_DeveloperSettings::Get())
	{
		return Settings->GetScalingGradeMultiplier(static_cast<uint8>(Grade));
	}

	// Fallback hardcoded defaults if settings unavailable
	switch (Grade)
	{
	case EInv_ScalingGrade::None: return 0.0f;
	case EInv_ScalingGrade::E:    return 0.25f;
	case EInv_ScalingGrade::D:    return 0.5f;
	case EInv_ScalingGrade::C:    return 0.75f;
	case EInv_ScalingGrade::B:    return 1.0f;
	case EInv_ScalingGrade::A:    return 1.25f;
	case EInv_ScalingGrade::S:    return 1.5f;
	default:                      return 0.0f;
	}
}

FText FInv_ScalingFragment::GetGradeDisplayText(EInv_ScalingGrade Grade)
{
	switch (Grade)
	{
	case EInv_ScalingGrade::None: return NSLOCTEXT("Scaling", "None", "-");
	case EInv_ScalingGrade::E:    return NSLOCTEXT("Scaling", "E", "E");
	case EInv_ScalingGrade::D:    return NSLOCTEXT("Scaling", "D", "D");
	case EInv_ScalingGrade::C:    return NSLOCTEXT("Scaling", "C", "C");
	case EInv_ScalingGrade::B:    return NSLOCTEXT("Scaling", "B", "B");
	case EInv_ScalingGrade::A:    return NSLOCTEXT("Scaling", "A", "A");
	case EInv_ScalingGrade::S:    return NSLOCTEXT("Scaling", "S", "S");
	default:                      return FText::GetEmpty();
	}
}

float FInv_ScalingFragment::CalculateScaledValue(float BaseValue, float SourceAttributeValue) const
{
	float GradeMultiplier = GetGradeMultiplier(ScalingGrade);

	if (GradeMultiplier <= 0.0f)
	{
		return BaseValue;
	}

	switch (ScalingMode)
	{
	case EInv_ScalingMode::Multiplicative:
		// Value * (1 + GradeMultiplier * SourceAttribute / 100)
		return BaseValue * (1.0f + GradeMultiplier * SourceAttributeValue / 100.0f);

	case EInv_ScalingMode::Additive:
		// Value + GradeMultiplier * SourceAttribute
		return BaseValue + GradeMultiplier * SourceAttributeValue;

	case EInv_ScalingMode::Curve:
		if (UCurveFloat* Curve = ScalingCurve.LoadSynchronous())
		{
			float CurveValue = Curve->GetFloatValue(SourceAttributeValue);
			return BaseValue * (1.0f + GradeMultiplier * CurveValue);
		}
		// Fallback to multiplicative if curve not set
		return BaseValue * (1.0f + GradeMultiplier * SourceAttributeValue / 100.0f);

	default:
		return BaseValue;
	}
}

void FInv_ScalingFragment::CreateFragmentVM(UInv_ItemVM* ItemVM, UObject* Outer) const
{
	if (!ItemVM || !Outer)
	{
		return;
	}

	// Display format: "STR: A" or "DEX: B"
	FText DisplayText = FText::Format(
		NSLOCTEXT("Scaling", "ScalingDisplay", "{0}: {1}"),
		AttributeLabel,
		GetGradeDisplayText(ScalingGrade)
	);

	UInv_TextVM* ScalingVM = NewObject<UInv_TextVM>(Outer);
	ScalingVM->SetTextData(
		DisplayText,
		EInv_TextStyle::Default,
		GetFragmentTag(),
		SortPriority
	);
	ItemVM->AddFragmentVM(ScalingVM);
}

// ============================================
// Socket Fragment Implementation
// ============================================

bool FInv_SocketFragment::InsertItem(UInv_InventoryItem* Item, int32 SocketIndex)
{
	if (!Item || !Sockets.IsValidIndex(SocketIndex))
	{
		return false;
	}

	FInv_SocketSlot& Socket = Sockets[SocketIndex];
	if (!Socket.IsEmpty())
	{
		return false; // Socket already occupied
	}

	// Verify item has enhancement or rune fragment
	const FInv_ItemManifest& Manifest = Item->GetItemManifest();
	bool bIsValidSocketItem = Manifest.GetFragmentOfType<FInv_EnhancementFragment>() != nullptr ||
	                          Manifest.GetFragmentOfType<FInv_RuneFragment>() != nullptr;

	if (!bIsValidSocketItem)
	{
		return false;
	}

	// TODO: Check socket type compatibility with item

	Socket.SlottedItem = Item;
	return true;
}

UInv_InventoryItem* FInv_SocketFragment::RemoveItem(int32 SocketIndex)
{
	if (!Sockets.IsValidIndex(SocketIndex))
	{
		return nullptr;
	}

	FInv_SocketSlot& Socket = Sockets[SocketIndex];
	UInv_InventoryItem* RemovedItem = Socket.GetSlottedItem();
	Socket.SetSlottedItem(nullptr);
	return RemovedItem;
}

TArray<const FInv_AttributeModifierFragment*> FInv_SocketFragment::GetAllSocketedModifiers() const
{
	TArray<const FInv_AttributeModifierFragment*> Result;

	for (const FInv_SocketSlot& Socket : Sockets)
	{
		UInv_InventoryItem* SlottedItem = Socket.GetSlottedItem();
		if (!SlottedItem || !IsValid(SlottedItem))
		{
			continue;
		}

		const FInv_ItemManifest& Manifest = SlottedItem->GetItemManifest();

		// Get modifiers from enhancement fragment
		if (const FInv_EnhancementFragment* Enhancement = Manifest.GetFragmentOfType<FInv_EnhancementFragment>())
		{
			for (const FInv_AttributeModifierFragment& Modifier : Enhancement->AttributeBonuses)
			{
				Result.Add(&Modifier);
			}
		}

		// Get modifiers from rune fragment
		if (const FInv_RuneFragment* Rune = Manifest.GetFragmentOfType<FInv_RuneFragment>())
		{
			for (const FInv_AttributeModifierFragment& Modifier : Rune->AttributeBonuses)
			{
				Result.Add(&Modifier);
			}
		}
	}

	return Result;
}

int32 FInv_SocketFragment::GetFilledSocketCount() const
{
	int32 Count = 0;
	for (const FInv_SocketSlot& Socket : Sockets)
	{
		if (!Socket.IsEmpty())
		{
			Count++;
		}
	}
	return Count;
}

void FInv_SocketFragment::CreateFragmentVM(UInv_ItemVM* ItemVM, UObject* Outer) const
{
	if (!ItemVM || !Outer)
	{
		return;
	}

	// Display format: "Sockets: 2/3"
	FText DisplayText = FText::Format(
		NSLOCTEXT("Sockets", "SocketDisplay", "Sockets: {0}/{1}"),
		FText::AsNumber(GetFilledSocketCount()),
		FText::AsNumber(GetTotalSocketCount())
	);

	UInv_TextVM* SocketVM = NewObject<UInv_TextVM>(Outer);
	SocketVM->SetTextData(
		DisplayText,
		EInv_TextStyle::Default,
		GetFragmentTag(),
		SortPriority
	);
	ItemVM->AddFragmentVM(SocketVM);
}

// ============================================
// Enhancement Fragment Implementation
// ============================================

void FInv_EnhancementFragment::CreateFragmentVM(UInv_ItemVM* ItemVM, UObject* Outer) const
{
	if (!ItemVM || !Outer)
	{
		return;
	}

	// Create VMs for each attribute bonus
	int32 ModifierPriority = 100;
	for (const FInv_AttributeModifierFragment& Bonus : AttributeBonuses)
	{
		UInv_LabeledValueVM* BonusVM = NewObject<UInv_LabeledValueVM>(Outer);

		EInv_ValueFormat ValueFormat = EInv_ValueFormat::PlusMinus;
		FText AttributeLabel = FText::FromString(Bonus.Attribute.GetName());
		FGameplayTag AttributeTag = FGameplayTag::RequestGameplayTag(
			FName(*FString::Printf(TEXT("Attribute.%s"), *Bonus.Attribute.GetName())),
			false
		);

		BonusVM->SetLabeledValueDataWithAttribute(
			AttributeLabel,
			Bonus.Magnitude,
			ValueFormat,
			FragmentTags::EnhancementFragment,
			AttributeTag,
			true,
			FText::GetEmpty(),
			ModifierPriority++
		);
		ItemVM->AddFragmentVM(BonusVM);
	}
}

// ============================================
// Rune Fragment Implementation
// ============================================

void FInv_RuneFragment::CreateFragmentVM(UInv_ItemVM* ItemVM, UObject* Outer) const
{
	if (!ItemVM || !Outer)
	{
		return;
	}

	// Create VMs for each attribute bonus
	int32 ModifierPriority = 100;
	for (const FInv_AttributeModifierFragment& Bonus : AttributeBonuses)
	{
		UInv_LabeledValueVM* BonusVM = NewObject<UInv_LabeledValueVM>(Outer);

		EInv_ValueFormat ValueFormat = EInv_ValueFormat::PlusMinus;
		FText AttributeLabel = FText::FromString(Bonus.Attribute.GetName());
		FGameplayTag AttributeTag = FGameplayTag::RequestGameplayTag(
			FName(*FString::Printf(TEXT("Attribute.%s"), *Bonus.Attribute.GetName())),
			false
		);

		BonusVM->SetLabeledValueDataWithAttribute(
			AttributeLabel,
			Bonus.Magnitude,
			ValueFormat,
			FragmentTags::RuneFragment,
			AttributeTag,
			true,
			FText::GetEmpty(),
			ModifierPriority++
		);
		ItemVM->AddFragmentVM(BonusVM);
	}

	// Create VMs for ability grants
	for (const FInv_AbilityGrantFragment& AbilityGrant : GrantedAbilities)
	{
		AbilityGrant.CreateFragmentVM(ItemVM, Outer);
	}
}