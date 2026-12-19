using UnrealBuildTool;
public class BattleRoyale : ModuleRules {
 public BattleRoyale(ReadOnlyTargetRules Target) : base(Target) {
 PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
 PublicDependencyModuleNames.AddRange(new string[] {"Core","CoreUObject","Engine","InputCore","EnhancedInput","ProceduralMeshComponent"});
 }
}
