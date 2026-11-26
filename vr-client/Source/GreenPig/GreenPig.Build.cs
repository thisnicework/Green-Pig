// 모듈 빌드 규칙. 기본 템플릿(Blank C++)의 모듈 이름 GreenPig와 맞춰야 합니다.

using UnrealBuildTool;

public class GreenPig : ModuleRules
{
	public GreenPig(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",	// EKeys (키보드 대체 엔코더 입력)
		});
	}
}
