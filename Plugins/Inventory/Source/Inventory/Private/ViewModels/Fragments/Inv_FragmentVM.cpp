#include "ViewModels/Fragments/Inv_FragmentVM.h"

TSubclassOf<UInv_Leaf> UInv_FragmentVM::GetLeafClass_Implementation() const
{
	return DefaultLeafClass;
}
