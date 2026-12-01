#include "ViewModels/Inv_ViewModelBase.h"

void UInv_ViewModelBase::Initialize(UObject* InContext)
{
	Context = InContext;
	bIsInitialized = true;
}

void UInv_ViewModelBase::Deinitialize()
{
	Context.Reset();
	bIsInitialized = false;
}
