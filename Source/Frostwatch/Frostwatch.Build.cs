using UnrealBuildTool;

public class Frostwatch : ModuleRules
{
    public Frostwatch(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "InputCore", "AIModule" });
        PrivateDependencyModuleNames.Add("NavigationSystem");
    }
}
