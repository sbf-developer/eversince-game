using UnrealBuildTool;

public class EversinceTarget : TargetRules
{
    public EversinceTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V5;
        ExtraModuleNames.Add("Eversince");
    }
}
