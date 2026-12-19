using UnrealBuildTool;
public class BattleRoyaleTarget : TargetRules {
 public BattleRoyaleTarget(TargetInfo Target) : base(Target) {
 Type = TargetType.Game; DefaultBuildSettings = BuildSettingsVersion.V5; ExtraModuleNames.Add("BattleRoyale");
 }
}