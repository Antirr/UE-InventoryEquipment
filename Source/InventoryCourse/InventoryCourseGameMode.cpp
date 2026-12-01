// Copyright Epic Games, Inc. All Rights Reserved.

#include "InventoryCourseGameMode.h"
#include "InventoryCourseCharacter.h"
#include "UObject/ConstructorHelpers.h"

AInventoryCourseGameMode::AInventoryCourseGameMode()
{
	// set default pawn class to our Blueprinted character
	static ConstructorHelpers::FClassFinder<APawn> PlayerPawnBPClass(TEXT("/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter"));
	if (PlayerPawnBPClass.Class != NULL)
	{
		DefaultPawnClass = PlayerPawnBPClass.Class;
	}
}
