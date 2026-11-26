// 돼지 placeholder 액터. 엔진 기본 도형(구, 원기둥, 원뿔)으로 만든 임시 돼지입니다.
// 나중에 실제 돼지 스켈레탈 메시로 교체할 때 이 클래스의 내부만 바꾸면 됩니다.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PigActor.generated.h"

class USceneComponent;
class UStaticMesh;
class UStaticMeshComponent;
class UMaterialInterface;

UCLASS()
class APigActor : public AActor
{
	GENERATED_BODY()

public:
	APigActor();

	/** 몸 색 지정. 다리는 약간 어둡게, 눈은 검정. */
	void SetPigColor(const FLinearColor& BodyColor);

	/** 걸을 때 몸을 위아래로 까딱이는 연출. */
	void Animate(float Time, bool bMoving);

private:
	UStaticMeshComponent* AddPart(const TCHAR* Name, UStaticMesh* Mesh, const FVector& Location, const FRotator& Rotation, const FVector& Scale);
	void ApplyColor(UStaticMeshComponent* Part, const FLinearColor& Color);

	UPROPERTY()
	USceneComponent* Pivot = nullptr;

	UPROPERTY()
	UStaticMesh* SphereMesh = nullptr;

	UPROPERTY()
	UStaticMesh* CylinderMesh = nullptr;

	UPROPERTY()
	UStaticMesh* ConeMesh = nullptr;

	UPROPERTY()
	UMaterialInterface* BaseMaterial = nullptr;

	UPROPERTY()
	TArray<UStaticMeshComponent*> BodyParts;

	UPROPERTY()
	TArray<UStaticMeshComponent*> LegParts;

	UPROPERTY()
	TArray<UStaticMeshComponent*> EyeParts;
};
