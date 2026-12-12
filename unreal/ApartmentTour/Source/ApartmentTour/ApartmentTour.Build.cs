using UnrealBuildTool;
public class ApartmentTour : ModuleRules {
    public ApartmentTour(ReadOnlyTargetRules Target) : base(Target) {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] {"Core","CoreUObject","Engine","InputCore","HTTP","XRBase"});
    }
}
