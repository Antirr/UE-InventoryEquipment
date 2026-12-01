#pragma once

#include "CoreMinimal.h"
#include "Inv_Leaf.h"
#include "Inv_Leaf_Timer.generated.h"

class UTextBlock;
class UProgressBar;
class UInv_TimerVM;

/**
 * Leaf widget for displaying timer/progress information.
 * Shows a progress bar and optional time remaining text.
 * Used for perishable items, crafting timers, cooldowns, etc.
 */
UCLASS()
class INVENTORY_API UInv_Leaf_Timer : public UInv_Leaf
{
	GENERATED_BODY()

public:
	virtual void NativePreConstruct() override;

	/** Set the timer ViewModel and bind to its values */
	virtual void SetViewModel_Implementation(UInv_FragmentVM* InViewModel) override;

	/** Update the display from ViewModel values */
	UFUNCTION(BlueprintCallable, Category = "Timer")
	void RefreshDisplay();

protected:
	/** Optional label text (e.g., "Freshness", "Cooldown") */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Timer")
	TObjectPtr<UTextBlock> Text_Label;

	/** Text showing remaining time (e.g., "1:30") */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Timer")
	TObjectPtr<UTextBlock> Text_Time;

	/** Progress bar showing elapsed/remaining progress */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Timer")
	TObjectPtr<UProgressBar> ProgressBar;

	/** The bound timer ViewModel */
	UPROPERTY(BlueprintReadOnly, Category = "Timer")
	TObjectPtr<UInv_TimerVM> TimerVM;

	/** If true, progress bar shows inverted (100% = fresh, 0% = spoiled) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Timer")
	bool bInvertProgress = true;

	/** Color for the progress bar when nearly full */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Timer|Style")
	FLinearColor FullColor = FLinearColor::Green;

	/** Color for the progress bar when nearly empty */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Timer|Style")
	FLinearColor EmptyColor = FLinearColor::Red;

	/** If true, lerp between FullColor and EmptyColor based on progress */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Timer|Style")
	bool bLerpColors = true;
};
