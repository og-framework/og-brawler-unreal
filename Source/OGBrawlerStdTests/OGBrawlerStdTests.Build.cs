// SPDX-License-Identifier: BUSL-1.1
using System.IO;
using UnrealBuildTool;
using EpicGames.Core;

public class OGBrawlerStdTests : TestModuleRules
{
	static OGBrawlerStdTests()
	{
		if (InTestMode)
		{
			TestMetadata = new Metadata();
			TestMetadata.TestName = "OGBrawlerStdTests";
			TestMetadata.TestShortName = "OGBrawlerStd";
			TestMetadata.ReportType = "xml";
		}
	}

	public OGBrawlerStdTests(ReadOnlyTargetRules Target) : base(Target, true)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		FPSemantics = FPSemanticsMode.Precise;
		PrivatePCHHeaderFile = EngineDirectory + "/Source/Runtime/Core/Public/CoreSharedPCH.h";

		PrivateDependencyModuleNames.AddRange(new string[] { "Core", "OGSimulation", "OGTickDriver", "OGSimulationJolt", "OGBrawler",
			"OGNet", "OGSimulationNet", "OGSimulationSession" });

		PublicSystemIncludePaths.Add(Path.Combine(
			Target.UEThirdPartySourceDirectory, "Catch2", "v3.4.0", "extras"));

		string PluginSource = Path.Combine(ModuleDirectory, "..", "..", "Plugins", "OGSimulation", "Source");
		PrivateIncludePaths.Add(Path.Combine(PluginSource, "og-sim-session", "og-sim-host"));
		PrivateIncludePaths.Add(Path.Combine(PluginSource, "OGNet", "og-net", "tests"));

		string TestSource = Path.Combine(ModuleDirectory, "..", "OGBrawlerTests", "extern", "og-brawler-tests", "Source");
		ConditionalAddModuleDirectory(new DirectoryReference(Path.Combine(TestSource, "OGBrawlerStdTests", "Std")));
	}
}
