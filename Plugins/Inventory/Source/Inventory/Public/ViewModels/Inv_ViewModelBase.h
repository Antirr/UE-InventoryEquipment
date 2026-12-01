#pragma once

#include "CoreMinimal.h"
#include "MVVMViewModelBase.h"
#include "Inv_ViewModelBase.generated.h"

/**
 * Base class for all inventory system ViewModels.
 * Provides common functionality for MVVM pattern implementation.
 */
UCLASS(Abstract, BlueprintType)
class INVENTORY_API UInv_ViewModelBase : public UMVVMViewModelBase
{
	GENERATED_BODY()

public:
	/** Initialize the ViewModel with a context object */
	virtual void Initialize(UObject* InContext);

	/** Cleanup when ViewModel is no longer needed */
	virtual void Deinitialize();

	/** Check if the ViewModel has been initialized */
	UFUNCTION(BlueprintCallable, Category = "ViewModel")
	bool IsInitialized() const { return bIsInitialized; }

protected:
	/** Helper to set a property and broadcast if changed */
	template<typename T>
	bool SetPropertyValue(T& CurrentValue, const T& NewValue, UE::FieldNotification::FFieldId FieldId)
	{
		if (CurrentValue != NewValue)
		{
			CurrentValue = NewValue;
			BroadcastFieldValueChanged(FieldId);
			return true;
		}
		return false;
	}

	/** Context object this ViewModel was initialized with */
	UPROPERTY(Transient)
	TWeakObjectPtr<UObject> Context;

private:
	bool bIsInitialized = false;
};
