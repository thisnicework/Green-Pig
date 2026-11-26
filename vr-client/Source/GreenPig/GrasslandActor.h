// 드넓은 평지 초원 맵을 코드로 생성하는 액터.
// 바이너리 맵 파일 없이 실행 시 지면, 풀, 태양, 하늘을 만든다.
// 플랫폼이 원점(0,0)에 오도록 중앙에 배치된다.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GrasslandActor.generated.h"

class USceneComponent;
class UStaticMeshComponent;
class UInstancedStaticMeshComponent;
class UStaticMesh;
class UMaterialInterface;

UCLASS()
class AGrasslandActor : public AActor
{
	GENERATED_BODY()

public:
	AGrasslandActor();

	virtual void BeginPlay() override;

	/** 지면 반변 (m). 기본 5km → 전체 10km x 10km */
	UPROPERTY(EditAnywhere, Category = "Grassland", meta = (ClampMin = "500", ClampMax = "50000"))
	float HalfSizeM = 5000.f;

	/** 풀 떨기 개수 */
	UPROPERTY(EditAnywhere, Category = "Grassland", meta = (ClampMin = "0", ClampMax = "100000"))
	int32 TuftCount = 20000;

	/** 풀 떨기가 퍼지는 반변 (m). 그 밖은 맨 초원 */
	UPROPERTY(EditAnywhere, Category = "Grassland")
	float TuftSpreadM = 300.f;

	/** 플랫폼 주변 비워 둘 반경 (m). 돼지가 풀에 파묻히지 않게 */
	UPROPERTY(EditAnywhere, Category = "Grassland")
	float ClearRadiusM = 3.f;

	UPROPERTY(EditAnywhere, Category = "Grassland")
	FLinearColor GroundColor = FLinearColor(0.30f, 0.50f, 0.18f);

	UPROPERTY(EditAnywhere, Category = "Grassland")
	FLinearColor TuftColor = FLinearColor(0.42f, 0.62f, 0.25f);

	/** 태양 고도 (음수 = 아래를 향함) */
	UPROPERTY(EditAnywhere, Category = "Sun", meta = (ClampMin = "-90", ClampMax = "0"))
	float SunPitchDeg = -35.f;

	UPROPERTY(EditAnywhere, Category = "Sun", meta = (ClampMin = "-180", ClampMax = "180"))
	float SunYawDeg = 120.f;

private:
	void BuildGround();
	void BuildTufts();
	void BuildLighting();

	UPROPERTY()
	USceneComponent* Root = nullptr;

	UPROPERTY()
	UStaticMeshComponent* Ground = nullptr;

	UPROPERTY()
	UInstancedStaticMeshComponent* Tufts = nullptr;

	UPROPERTY()
	UMaterialInterface* BaseMaterial = nullptr;
};
