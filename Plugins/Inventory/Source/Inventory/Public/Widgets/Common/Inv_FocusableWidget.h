#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "Inv_FocusableWidget.generated.h"

/**
 * Minimal focusable widget base class for CommonUI integration.
 * Provides focus support without any button styling or behavior.
 * Use this when you want custom hover/click handling without UCommonButtonBase overhead.
 */
UCLASS()
class INVENTORY_API UInv_FocusableWidget : public UCommonUserWidget
{
	GENERATED_BODY()

public:
	UInv_FocusableWidget(const FObjectInitializer& ObjectInitializer);

	// ============================================
	// Focus State
	// ============================================

	/** Check if this widget currently has focus */
	UFUNCTION(BlueprintCallable, Category = "Focus")
	bool IsFocused() const { return bIsFocused; }

	/** Check if this widget is currently hovered - uses UWidget::IsHovered() */

	/** Programmatically set focus to this widget */
	UFUNCTION(BlueprintCallable, Category = "Focus")
	void SetWidgetFocus();

	// ============================================
	// Events (Blueprint Implementable)
	// ============================================

	/** Called when widget receives focus */
	UFUNCTION(BlueprintImplementableEvent, Category = "Focus", meta = (DisplayName = "On Focused"))
	void BP_OnFocused();

	/** Called when widget loses focus */
	UFUNCTION(BlueprintImplementableEvent, Category = "Focus", meta = (DisplayName = "On Unfocused"))
	void BP_OnUnfocused();

	/** Called when widget is hovered (mouse) */
	UFUNCTION(BlueprintImplementableEvent, Category = "Focus", meta = (DisplayName = "On Hovered"))
	void BP_OnHovered();

	/** Called when widget is unhovered (mouse) */
	UFUNCTION(BlueprintImplementableEvent, Category = "Focus", meta = (DisplayName = "On Unhovered"))
	void BP_OnUnhovered();

	/** Called when widget is clicked (mouse or confirm action) */
	UFUNCTION(BlueprintImplementableEvent, Category = "Focus", meta = (DisplayName = "On Clicked"))
	void BP_OnClicked();

	/** Called when context action is triggered (right-click or context button) */
	UFUNCTION(BlueprintImplementableEvent, Category = "Focus", meta = (DisplayName = "On Context Action"))
	void BP_OnContextAction();

protected:
	// ============================================
	// Native Overrides
	// ============================================

	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	virtual FReply NativeOnFocusReceived(const FGeometry& InGeometry, const FFocusEvent& InFocusEvent) override;
	virtual void NativeOnFocusLost(const FFocusEvent& InFocusEvent) override;

	virtual void NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnMouseLeave(const FPointerEvent& InMouseEvent) override;

	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

	// ============================================
	// Native Event Handlers (C++ Override Points)
	// ============================================

	/** Called when focused - override in C++ subclasses */
	virtual void HandleFocused();

	/** Called when unfocused - override in C++ subclasses */
	virtual void HandleUnfocused();

	/** Called when hovered - override in C++ subclasses */
	virtual void HandleHovered();

	/** Called when unhovered - override in C++ subclasses */
	virtual void HandleUnhovered();

	/** Called when clicked - override in C++ subclasses */
	virtual void HandleClicked();

	/** Called when context action triggered - override in C++ subclasses */
	virtual void HandleContextAction();

	// ============================================
	// Configuration
	// ============================================

	/** Keys that trigger the click action when focused */
	UPROPERTY(EditAnywhere, Category = "Input")
	TArray<FKey> ClickKeys;

	/** Keys that trigger the context action when focused */
	UPROPERTY(EditAnywhere, Category = "Input")
	TArray<FKey> ContextKeys;

private:
	/** Current focus state */
	bool bIsFocused = false;

	/** Track if mouse button is currently down on this widget */
	bool bIsPressed = false;
};
