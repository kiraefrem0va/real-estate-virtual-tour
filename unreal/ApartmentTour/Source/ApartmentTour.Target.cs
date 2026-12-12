using UnrealBuildTool;
public class ApartmentTourTarget : TargetRules {
    public ApartmentTourTarget(TargetInfo Target) : base(Target) {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V7;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
        ExtraModuleNames.Add("ApartmentTour");
    }
}
