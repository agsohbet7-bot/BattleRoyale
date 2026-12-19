using UnrealBuildTool;
public class BattleRoyaleEditorTarget : TargetRules {
 public BattleRoyaleEditorTarget(TargetInfo Target) : base(Target) {
 Type = TargetType.Editor; DefaultBuildSettings = BuildSettingsVersion.V5; ExtraModuleNames.Add("BattleRoyale");
 }
}