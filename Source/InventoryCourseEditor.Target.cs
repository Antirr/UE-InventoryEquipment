// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;
using System.Collections.Generic;

public class InventoryCourseEditorTarget : TargetRules
{
	public InventoryCourseEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V6;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_7;
		ExtraModuleNames.Add("InventoryCourse");

		// Required for UE 5.7 shared build environment compatibility
		bOverrideBuildEnvironment = true;
	}
}
