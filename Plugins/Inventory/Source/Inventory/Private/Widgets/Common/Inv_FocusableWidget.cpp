#include "Widgets/Common/Inv_FocusableWidget.h"
#include "Framework/Application/SlateApplication.h"

UInv_FocusableWidget::UInv_FocusableWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// Set widget to be focusable
	SetIsFocusable(true);

	// Default click keys (Enter, Space, Gamepad Face Button Bottom)
	ClickKeys.Add(EKeys::Enter);
	ClickKeys.Add(EKeys::SpaceBar);
	ClickKeys.Add(EKeys::Gamepad_FaceButton_Bottom); // Gamepad A/Cross

	// Default context keys (Gamepad Face Button Left for context menu)
	ContextKeys.Add(EKeys::Gamepad_FaceButton_Left); // X/Square
}

void UInv_FocusableWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
}

void UInv_FocusableWidget::NativeConstruct()
{
	Super::NativeConstruct();
}

void UInv_FocusableWidget::NativeDestruct()
{
	Super::NativeDestruct();
}

void UInv_FocusableWidget::SetWidgetFocus()
{
	if (TSharedPtr<SWidget> SafeWidget = GetCachedWidget())
	{
		FSlateApplication::Get().SetKeyboardFocus(SafeWidget);
	}
}

// ============================================
// Focus Handling
// ============================================

FReply UInv_FocusableWidget::NativeOnFocusReceived(const FGeometry& InGeometry, const FFocusEvent& InFocusEvent)
{
	bIsFocused = true;
	HandleFocused();
	BP_OnFocused();

	return Super::NativeOnFocusReceived(InGeometry, InFocusEvent);
}

void UInv_FocusableWidget::NativeOnFocusLost(const FFocusEvent& InFocusEvent)
{
	bIsFocused = false;
	bIsPressed = false;
	HandleUnfocused();
	BP_OnUnfocused();

	Super::NativeOnFocusLost(InFocusEvent);
}

// ============================================
// Mouse Handling
// ============================================

void UInv_FocusableWidget::NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseEnter(InGeometry, InMouseEvent);

	// Set focus on hover - unifies mouse and keyboard/gamepad behavior
	SetWidgetFocus();

	HandleHovered();
	BP_OnHovered();
}

void UInv_FocusableWidget::NativeOnMouseLeave(const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseLeave(InMouseEvent);

	bIsPressed = false;
	HandleUnhovered();
	BP_OnUnhovered();
}

FReply UInv_FocusableWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		bIsPressed = true;
		// Set focus on mouse down
		SetWidgetFocus();
		return FReply::Handled();
	}
	else if (InMouseEvent.GetEffectingButton() == EKeys::RightMouseButton)
	{
		HandleContextAction();
		BP_OnContextAction();
		return FReply::Handled();
	}

	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

FReply UInv_FocusableWidget::NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		if (bIsPressed && IsHovered())
		{
			HandleClicked();
			BP_OnClicked();
		}
		bIsPressed = false;
		return FReply::Handled();
	}

	return Super::NativeOnMouseButtonUp(InGeometry, InMouseEvent);
}

// ============================================
// Keyboard/Gamepad Handling
// ============================================

FReply UInv_FocusableWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	const FKey Key = InKeyEvent.GetKey();

	// Check for click keys
	for (const FKey& ClickKey : ClickKeys)
	{
		if (Key == ClickKey)
		{
			HandleClicked();
			BP_OnClicked();
			return FReply::Handled();
		}
	}

	// Check for context keys
	for (const FKey& ContextKey : ContextKeys)
	{
		if (Key == ContextKey)
		{
			HandleContextAction();
			BP_OnContextAction();
			return FReply::Handled();
		}
	}

	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

// ============================================
// Virtual Handler Implementations (empty by default)
// ============================================

void UInv_FocusableWidget::HandleFocused()
{
	// Override in subclasses
}

void UInv_FocusableWidget::HandleUnfocused()
{
	// Override in subclasses
}

void UInv_FocusableWidget::HandleHovered()
{
	// Override in subclasses
}

void UInv_FocusableWidget::HandleUnhovered()
{
	// Override in subclasses
}

void UInv_FocusableWidget::HandleClicked()
{
	// Override in subclasses
}

void UInv_FocusableWidget::HandleContextAction()
{
	// Override in subclasses
}
