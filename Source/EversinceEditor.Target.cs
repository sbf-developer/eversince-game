using UnrealBuildTool;

public class EversinceEditorTarget : TargetRules
{
    public EversinceEditorTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V5;
        ExtraModuleNames.Add("Eversince");
    }
}
