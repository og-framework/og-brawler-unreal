// SPDX-License-Identifier: BUSL-1.1

using UnrealBuildTool;

[SupportedPlatforms(UnrealPlatformClass.Desktop)]
public class OGBrawlerStdTestsTarget : TestTargetRules
{
    public OGBrawlerStdTestsTarget(TargetInfo Target) : base(Target)
    {
        bWithLowLevelTestsOverride = true;

        bCompileAgainstEngine = false;
        bCompileAgainstCoreUObject = false;
        bCompileAgainstApplicationCore = false;

        LaunchModuleName = "OGBrawlerStdTests";
    }
}
